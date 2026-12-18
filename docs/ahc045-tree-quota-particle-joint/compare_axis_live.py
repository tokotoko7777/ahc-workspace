#!/usr/bin/env python3
"""Sequential signed development comparison, official tester plus independent checks."""
import argparse, fcntl, gzip, hashlib, json, math, os, re, subprocess, time
from pathlib import Path

def hash_of(buf):
    return hashlib.sha256(buf).hexdigest()

def weights(case):
    a=list(map(int,case.split()))
    n,m,q,l,w=a[:5]
    sizes=a[5:5+m]
    xy=list(zip(a[5+m+4*n::2],a[5+m+4*n+1::2],strict=True))
    assert len(xy)==n
    def dist(i,j):
        x,y=xy[i];u,v=xy[j]
        return math.isqrt((x-u)**2+(y-v)**2)
    return sizes,dist

def connect(z,edges):
    p={v:v for v in z}
    def root(v):
        while p[v]!=v:
            p[v]=p[p[v]]
            v=p[v]
        return v
    for u,v in edges:
        a,b=root(u),root(v)
        if a==b:
            continue
        p[a]=b
    return {v:root(v) for v in z}

def mst(z,d):
    assert len(z)==len(set(z))
    z=sorted(z);p={v:v for v in z}
    def root(v):
        while p[v]!=v:
            p[v]=p[p[v]]
            v=p[v]
        return v
    t=[]
    for w,u,v in sorted((d(u,v),u,v) for i,u in enumerate(z) for v in z[i+1:]):
        a,b=root(u),root(v)
        if a!=b:
            p[a]=b;t.append((u,v))
    return t

def recut_audit(case, queries, stderr):
    sizes,d=weights(case)
    evidence=[]
    for line in stderr.splitlines():
        tokens=line.split()
        if not tokens or tokens[0]!=b'ER_ACCEPT':continue
        qi,k=map(int,tokens[1:3]);z=[tuple(map(int,x.split(b':'))) for x in tokens[3:3+k]]
        assert 1<=qi<=len(queries) and 2<=k<=4
        assert len(set(v for v,_ in z))==len(z)
        s=[q for _,q in z];assert s==[sizes[i] for i,_ in z]
        u=sum(s);data=list(map(int,tokens[3+k:]))
        assert len(data)==u*2+(k-1)*2
        get=lambda i:[tuple(data[i+sum(s[:j]):i+sum(s[:j+1])]) for j in range(k)]
        before=get(0);after=get(u)
        cut={tuple(sorted(ab)) for ab in zip(data[2*u::2],data[2*u+1::2])}
        union=set(data[:u])
        assert len(union)==u and union==set(data[u:2*u]) and union.issubset(queries[qi-1])
        rt=mst(queries[qi-1],d)
        t={e for e in rt if set(e)<=union}
        assert len(t)==u-1 and cut<=t and len(cut)==k-1
        label={v:j for j,x in enumerate(before) for v in x}
        lc=[(label[v],label[w]) for v,w in cut];assert all(a!=b for a,b in lc)
        assert len(set(connect(range(k),lc).values()))==1
        primary={e for a in after for e in mst(a,d)};assert t-cut==primary
        old=sum(d(*e) for a in before for e in mst(a,d));new=sum(d(*e) for e in primary)
        assert new<=old
        evidence.append({'question':qi,'group_sizes':s,'old':old,'new':new,'gain':old-new})
    return evidence

def summary(rows,arms):
    out={}
    for split in ('all',*sorted({r['split'] for r in rows})):
        rr=[r for r in rows if split=='all' or r['split']==split]
        if not rr:continue
        o={}
        for a in arms:
            x=[r['arms'][a] for r in rr];wall=max(r['wall'] for r in x)
            o[a]={'total':sum(r['score'] for r in x),'queries':sum(r['queries'] for r in x),
                  'max_wall':wall,'max_cpu':max(r['cpu'] for r in x),'sum_cpu':sum(r['cpu'] for r in x),
                  'over_1_9':sum(r['wall']>=1.9 for r in x),'min_internal_margin_us':min(r['model_headroom_us'] for r in x),
                  'min_external_margin_to_1_9':min(r['safe_headroom_wall'] for r in x),'moves':sum(len(r['recuts']) for r in x),
                  'move_gain':sum(p['gain'] for r in x for p in r['recuts']),
                  'reported_qgain':sum(r['recut_diag'][5] if r['recut_diag'] else 0 for r in x),
                  'max_ms_recut':max(r['recut_diag'][7]/1000 if r['recut_diag'] else 0 for r in x)}
        for a in arms[1:]:
            for b in ('base',):
                diff=[r['arms'][a]['score']-r['arms'][b]['score'] for r in rr]
                pct=[100*d/r['arms'][b]['score'] for d,r in zip(diff,rr)]
                o[f'{a}_vs_{b}']={'delta':sum(diff),'delta_pct':100*sum(diff)/o[b]['total'],
                    'without_max_gain':sum(diff)-min(diff),'W':sum(x<0 for x in diff),'T':sum(x==0 for x in diff),
                    'L':sum(x>0 for x in diff),'worst_pct':max(pct),'best_pct':min(pct),
                    'equal_pre_prefix':sum(r['match'][a] for r in rr)}
        if 'shadow' in arms and 'candidate' in arms:
            diff=[r['arms']['candidate']['score']-r['arms']['shadow']['score'] for r in rr]
            o['candidate_vs_shadow']={'delta':sum(diff),'delta_pct':100*sum(diff)/o['shadow']['total'],
                'without_max_gain':sum(diff)-min(diff),'W':sum(x<0 for x in diff),'T':sum(x==0 for x in diff),
                'L':sum(x>0 for x in diff)}
        out[split]={'cases':len(rr),**o}
    return out

def main():
    p=argparse.ArgumentParser()
    p.add_argument('root',type=Path)
    p.add_argument('lock',type=Path)
    p.add_argument('--cpu',type=int,default=6)
    p.add_argument('--arms',nargs='+',default=['base','candidate','shadow'])
    p.add_argument('--subset',type=Path)
    p.add_argument('--manifest',type=Path)
    p.add_argument('--inputs',type=Path)
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--fixed-work',action='store_true')
    a=p.parse_args()
    os.sched_setaffinity(0,{a.cpu})
    r=a.root.resolve();a.out.mkdir(exist_ok=True,parents=True)
    import sys
    sys.path.insert(0,str(r/'evidence/tests'))
    from independent import score
    data_root=a.inputs or r/'dev'
    manifest=a.manifest or data_root/'original.json'
    j=json.loads(manifest.read_text())
    if a.subset:j=[x for x in j if x['split']+':'+x['file'] in a.subset.read_text().split()]
    assert j
    tester=r/'materials/tools/target/release/tester'
    timing=r/'solver_time'
    metadata=dict(fixed_work=a.fixed_work,cpu=a.cpu,lock=p_lock(a.lock),tester=hash_of(tester.read_bytes()),
            scoring=hash_of((r/'evidence/tests/independent.py').read_bytes()),
            manifest=hash_of(manifest.read_bytes()),
            arms={k:hash_of((r/k).read_bytes()) for k in a.arms})
    f=a.out/'meta.json'
    if f.exists():assert metadata==json.loads(f.read_text())
    f.write_text(json.dumps(metadata,indent=2)+'\n')
    rows=[]
    for i,v in enumerate(j):
        case=(data_root/v['split']/'in'/(v['file']+'.txt')).read_bytes()
        assert v['sha256']==hash_of(case)
        name=v['split']+'-'+v['file']
        full=a.out/(name+'.json')
        if full.exists():
            z=json.loads(full.read_text())
            assert z['sha256']==v['sha256']
            rows.append(z);continue
        z={'split':v['split'],'file':v['file'],'seed':v['seed'],'sha256':v['sha256'],
           'M':int(v['M']),'L':int(v['L']),'W':int(v['W']),'arms':{},'match':{}}
        n=len(a.arms);ix=i%(2*n)
        order=a.arms[(ix%n):]+a.arms[:(ix%n)]
        if ix>=n:order=order[::-1]
        qt={}
        with a.lock.open('r') as locker:
            fcntl.flock(locker,fcntl.LOCK_EX)
            for arm in order:
                tick=time.monotonic()
                u=subprocess.run([tester,timing,r/arm],input=case,capture_output=True,timeout=(10 if a.fixed_work else 2.25))
                wall=time.monotonic()-tick
                st=u.stderr
                out=u.stdout
                comp=re.search(rb'^Score = (\d+)$',st,re.M)
                ct=re.search(rb'^D2_SOLVER_CPU ([0-9.]+)$',st,re.M)
                qf=re.search(rb'^QFLOW (.*)$',st,re.M)
                er=re.search(rb'^EARLYRECUT (.*)$',st,re.M)
                for ext,buffer in [('out',out),('log',st)]:
                    (a.out/(name+'-'+arm+'.'+ext+'.gz')).write_bytes(gzip.compress(buffer,mtime=0))
                assert u.returncode==0 and comp and ct and qf,(wall,u.returncode,st.decode(errors='replace'))
                sc=score(case,out)
                assert int(comp[1])==sc['score'] and (wall<2 or a.fixed_work),(wall,comp[1],sc)
                qt[arm]=[tuple(map(int,line.split()[2:])) for line in out.splitlines() if line.startswith(b'? ')]
                cert=recut_audit(case,qt[arm],st)
                margin=re.search(rb'^FOCUS_MARGIN (-?\d+)$',st,re.M)
                axis=re.search(rb'^AXISFIT (.+)$',st,re.M)
                assert margin
                sc.update(fit_diag=list(map(int,axis[1].split())) if axis else None,
                    model_headroom_us=int(margin[1]),safe_headroom_wall=1.9-wall,wall=wall,cpu=float(ct[1]),qflow=list(map(int,qf[1].split())),
                    recut_diag=[float(x) for x in er[1].split()] if er else None,recuts=cert,
                    out_sha256=hash_of(out),log_sha256=hash_of(st))
                if cert:assert er and int(sc['recut_diag'][4])==len(cert)
                z['arms'][arm]=sc
        for arm in a.arms[1:]:
            c=z['arms'][arm]['qflow'][3]
            b=z['arms']['base']['qflow'][3]
            z['match'][arm]=c==b and qt[arm][:c]==qt['base'][:b]
        if a.fixed_work:
            assert all(z['match'].values()),z
            assert z['arms']['shadow']['out_sha256']==z['arms']['base']['out_sha256'],z
            if not z['arms']['candidate']['recuts']:
                assert z['arms']['candidate']['out_sha256']==z['arms']['base']['out_sha256'],z
        full.write_text(json.dumps(z)+'\n')
        rows.append(z)
        print(name,' '.join(f"{k}={z['arms'][k]['score']}({z['arms'][k]['wall']:.3f},{len(z['arms'][k]['recuts'])})" for k in a.arms),flush=True)
    s=summary(rows,a.arms)
    (a.out/'summary.json').write_text(json.dumps(s,indent=2)+'\n')
    print(json.dumps(s,indent=2))
def p_lock(path):
    st=path.stat()
    return f'{st.st_dev}:{st.st_ino}'
if __name__=='__main__':
    main()

