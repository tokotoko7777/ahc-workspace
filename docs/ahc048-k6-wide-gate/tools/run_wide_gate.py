#!/usr/bin/env python3
"""AHC048 K6 48+48 approved gate: raw dialogue, no system cases or rank."""
import argparse, collections, csv, hashlib, json, math, os, random, re, resource, statistics, struct, subprocess, sys, time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'src'))
from replay import replay
from replay_bits import replay_bits
MAX=(1<<63)-1
MODE=dict(A='k5-portfolio',B='k6-shadow',D='k6-portfolio')
CAP=2.60
K6_COMPARE=('ready','score','done','hash','ops','pours','wraps','shortcuts','spine','outer','line','leaf','charge','polls','stop')
def digest(b):return hashlib.sha256(b).hexdigest()
def loadcsv(p):return list(csv.DictReader(p.open()))
def dump(p,v):p.write_text(json.dumps(v,indent=2,sort_keys=True)+'\n')
def cpu():
    o=resource.getrusage(resource.RUSAGE_CHILDREN)
    return o.ru_utime+o.ru_stime
def marker(b,tag,required=True):
    x=[r.split()[1:] for r in b.decode().splitlines() if r.startswith(tag+' ')]
    if not x and not required:return None
    assert len(x)==1,(tag,len(x))
    z=x[0]
    assert len(z)%2==0
    return {k:int(v) if v not in {'A','B','D','W','R'} and re.fullmatch('-?[0-9]+',v) else v
        for k,v in zip(z[::2],z[1::2],strict=True)}
def normalized(x):
    if not x:return x
    return {k:v for k,v in x.items() if not k.startswith('us') and not k.endswith('_us')}
def stats_file(out,obj):
    if not obj:return
    ks=list(dict.fromkeys(i for r in obj for i in r))
    with out.open('w') as f:
        w=csv.DictWriter(f,ks,lineterminator='\n');w.writeheader();w.writerows(obj)

class Pilot:
    def __init__(self,assets,out,rows,raw,paths):
        self.assets=assets
        self.out=out
        self.paths=paths
        self.rows=rows
        self.raw=raw
        self.bins={'A':ROOT/'bin/A-frozen','B':ROOT/'bin/BD-optin','D':ROOT/'bin/BD-optin'}
        self.clocks={'A':ROOT/'bin/A-clock','B':ROOT/'bin/BD-clock','D':ROOT/'bin/BD-clock'}
        self.default_clocks={'A':ROOT/'bin/A-clock-default','D':ROOT/'bin/BD-clock-default'}
        self.vis=ROOT/'bin/official-vis'
        self.judge=out/'judge-scratch';self.judge.mkdir()
        self.single=out/'single';self.single.mkdir()
        self.record=out/'raw-results.jsonl'
        self.flat=[]
    def exact(self,case,path,blob):
        z=subprocess.run([self.vis,self.paths[case],path],cwd=self.judge,input=b'',capture_output=True,timeout=12)
        sibling=path.with_suffix(path.suffix+'.judge')
        sibling.write_bytes(z.stdout)
        if z.stderr:sibling.with_suffix(sibling.suffix+'.stderr').write_bytes(z.stderr)
        m=re.fullmatch(rb'Score = (\d+)\s*',z.stdout)
        assert z.returncode==0 and m,(z.returncode,z.stdout[:220],z.stderr[:220])
        v=int(m[1]);assert v>0
        a=replay(self.raw[case],blob);b=replay_bits(self.raw[case],blob)
        assert a[:3]==b[:3] and a[0]==b[0]==v,(v,a[:3],b[:3])
        return dict(score=v,pours=a[1],ops=a[2],out_sha=digest(blob),judge_sha=digest(z.stdout),
                    independent=True,raw_official_score=v)
    def call(self,case,mode,label,work=0,tape=None,clock='',draw=False,noarg=False):
        r=self.rows[case]
        kind='clock' if clock else 'fixed-draw' if draw else 'fixed' if work else 'live'
        active=int(r['eligible'])
        s=dict(case=case,layer=r['layer'],subgroup=r['subgroup'],K=int(r['K']),T=int(r['T']),D=int(r['D']),arm=mode,label=label,
               kind=kind,work=work,actual_clock=clock,clock_default=int(noarg),
               eligible=active,input_sha=r['sha256'],seed=int(r['seed']),valid=False,status='not-run')
        d=self.single/case;d.mkdir(exist_ok=True)
        ext=d/label
        env=dict(os.environ)
        for a in ('AHC_CLOCK_RECORD','AHC_CLOCK_REPLAY','AHC_CLOCK_POLICY_CAP'):env.pop(a,None)
        if clock:env['AHC_CLOCK_'+clock]=str(tape)
        if noarg:
            assert clock and not draw and work==0 and mode in 'AD'
            cmd=[self.default_clocks[mode]]
        else:cmd=[(self.clocks if clock else self.bins)[mode],MODE[mode],str(work)]
        if draw:cmd.append(ext)
        u=cpu();t=time.monotonic_ns()
        try:
            p=subprocess.run(cmd,input=self.raw[case],capture_output=True,timeout=12 if (clock or work) else 3.2,env=env)
            s['status']='ok' if p.returncode==0 else 'exit'
            s['returncode']=p.returncode
        except subprocess.TimeoutExpired as why:
            p=why;s['status']='timeout'
        s['wall']=(time.monotonic_ns()-t)*1e-9
        s['cpu']=cpu()-u
        out=p.stdout or b'';err=p.stderr or b''
        path=d/(label+'.out');path.write_bytes(out);(d/(label+'.err')).write_bytes(err)
        s.update(out_sha=digest(out),err_sha=digest(err))
        if s['status']=='ok':
            try:
                q=self.exact(case,path,out);s.update(q);s['valid']=True
                tr=marker(err,'TRACE048');assert tr['fixed']==work
                k4=marker(err,'K4DUAL')
                assert bool(k4['applicable'])==(s['K']==4 and s['T']>=12004)
                assert k4['chosen'] in (0,19,38)
                if not k4['applicable']:assert k4['q19_done']==k4['q38_done']==k4['chosen']==0
                k5=marker(err,'K5PILOT',False)
                k6=marker(err,'K6PILOT',False)
                run=marker(err,'RUN048')
                assert bool(k5)==(s['K']==5 and s['T']>=14005)
                assert bool(k6)==(bool(active) and mode in 'BD')
                render=marker(err,'RENDER048')
                if s['K']<=7 or s['T']<16000:assert render['legacy']==render['moving']==0
                s.update(trace=tr,k4=normalized(k4),k5=normalized(k5),k6=k6,
                         render=normalized(render),old_run=normalized(run))
                assert k4['old']==run['actual']
                expected=k4['q'+str(k4['chosen'])] if k4['chosen'] else run['actual']
                if k5:
                    assert k5['arm']==3 and k5['old']==run['actual']
                    expected=k5['actual']
                if k6:
                    assert k6['arm']==(1 if mode=='B' else 2) and k6['old']==run['actual']
                    assert 0<=k6['done']<=1000 and k6['ready'] in (0,1)
                    if k6['ready']:
                        assert k6['done']==1000 and k6['score']<MAX and 0<k6['ops']<=min(s['T'],16006)
                        assert 1000<=k6['pours']<=1005 and k6['spine']==3 and k6['stop']=='complete'
                    else:
                        assert k6['score']==MAX and k6['chosen']==0
                    chosen=(30 if mode=='D' and k6['ready'] and k6['score']<k6['old'] else 0)
                    assert k6['chosen']==chosen
                    expected=k6['score'] if chosen else k6['old']
                    assert k6['actual']==expected
                assert expected==q['score'],(expected,q)
                if clock:s['clock']=marker(err,'CLOCKCHECK')
                if draw:
                    assert mode=='B' and k6['ready']
                    p2=d/(label+'.k6.out');p3=d/(label+'.k6.dose')
                    b=p2.read_bytes()
                    detail=self.exact(case,p2,b)
                    assert (detail['score'],detail['pours'],detail['ops'])==(k6['score'],k6['pours'],k6['ops'])
                    w=[tuple(map(int,row.split())) for row in p3.read_text().splitlines()]
                    assert len(w)==1001 and w[0]==(1000,30)
                    assert all(len(u)==6 and min(u)>=0 and sum(u)==30 for u in w[1:])
                    s['candidate_development']=dict(**detail,dose_sha=digest(p3.read_bytes()))
                if kind=='live' and s['wall']>CAP:s['status']='wall-guard'
            except Exception as ex:
                s['status']='validator';(d/(label+'.failure')).write_text(repr(ex)+'\n')
        self.flat.append(s)
        with self.record.open('a') as f:f.write(json.dumps(s,separators=(',',':'))+'\n')
        info=s.get('k6') or {}
        print(kind,case,label,s['status'],s.get('score','?'),f"{s['wall']:.6f}",info.get('done','-'),info.get('chosen','-'),flush=True)
        return s

def sound(z):return z['valid'] and z['status']=='ok'
def same(a,b):
    return sound(a) and sound(b) and all(a[k]==b[k] for k in ('out_sha','score','pours','ops','trace','k4','k5','k6','render','old_run'))
def candidate_equal(*r):
    if not all(s.get('k6') and s['k6']['ready'] for s in r):return False
    a=r[0]['k6']
    return all(all(a[k]==t['k6'][k] for k in K6_COMPARE) for t in r[1:])
def verify_clock_file(p,rs):
    data=p.read_bytes() if p.is_file() else b''
    q=[k for k, in struct.iter_unpack('@q',data)] if len(data)%8==0 else []
    ok=(bool(q) and q==sorted(q) and all(sound(r) and r.get('clock') and r['clock']['positions']==r['clock']['reads']==len(q)
        and r['clock']['extra']==r['clock']['anchors']==0 for r in rs))
    return dict(consumption_ok=bool(ok),tape_hash=digest(data),positions=len(q),extra=[r.get('clock',{}).get('extra') for r in rs])
def boot(gr,key):
    r=random.Random(660482019);s=[]
    for _ in range(20000):s.append(statistics.mean(statistics.mean(r.choice(group)[key] for j in group) for group in gr))
    s.sort()
    return dict(mean=statistics.mean(statistics.mean(z[key] for z in p) for p in gr),upper95=s[math.ceil(len(s)*.95)-1])

def summarize(p,pos,off,fixed,ref,clocks):
    ds=[]
    for r in pos:
        key=r;live=pos[r];a,b,d=[live[k] for k in 'ABD'];z=ref[key]
        good=all(sound(j) for j in (a,b,d,z))
        same_work=candidate_equal(b,d,z)
        chosen=(d.get('k6') or {}).get('chosen')
        same_draw=bool(chosen==0 or (chosen==30 and d['out_sha']==z.get('candidate_development',{}).get('out_sha')))
        qa,qb,qd=[i.get('score',0) for i in (a,b,d)]
        ds.append(dict(case=key,layer=p.rows[key]['layer'],subgroup=p.rows[key]['subgroup'],A=qa,B=qb,D=qd,
                       good=good,work_equal=same_work,draw_equal=same_draw,chosen_q=chosen,
                       q30_done_B=(b.get('k6') or {}).get('done',0),q30_done_D=(d.get('k6') or {}).get('done',0),
                       A_old_done=a.get('trace',{}).get('completed'),B_old_done=b.get('trace',{}).get('completed'),
                       D_old_done=d.get('trace',{}).get('completed')))
    stats_file(p.out/'positive-compare.csv',ds)
    cmp={}
    for layer in ('natural','boundary','highD','highD-boundary','highD-long','all'):
        q=[z for z in ds if layer=='all' or z['layer']==layer or z['subgroup']==layer]
        items={}
        for a in 'AB':
            g=[j[a]-j['D'] for j in q if j[a] and j['D']]
            items[a]=dict(n=len(g),gain=sum(g),max_excluded=sum(g)-max(g,default=0),
                           min=min(g,default=0),wins=sum(x>0 for x in g),ties=sum(x==0 for x in g),losses=sum(x<0 for x in g))
        cmp[layer]=items
    bad=[u['case'] for u in ds if not (u['good'] and u['work_equal'] and u['draw_equal'] and u['D']<=min(u['A'],u['B']))]
    benefit=all(cmp[l][a]['n']>0 and cmp[l][a]['gain']>0 and cmp[l][a]['max_excluded']>0 for l in ('natural','boundary','highD','all') for a in 'AB')
    og=[];groups=collections.defaultdict(list)
    for k,d in off.items():
        u=[d[z] for z in ('A1','A2','D1','D2')]
        if not all(v.get('score',0)>0 for v in u):continue
        a,b,e,f=[math.log(v['score']) for v in u]
        mm=dict(case=k,layer=p.rows[k]['layer'],A1=u[0]['score'],A2=u[1]['score'],D1=u[2]['score'],D2=u[3]['score'],
                delta=(e+f-a-b)/2,width=abs(e-f)-abs(a-b),tail=max(e,f)-max(a,b),
                bytes_A=u[0]['out_sha']==u[1]['out_sha'],bytes_D=u[2]['out_sha']==u[3]['out_sha'])
        og.append(mm);groups[mm['layer']].append(mm)
    if og:stats_file(p.out/'off-variance.csv',og)
    if len(og)==48 and len(groups)==4 and all(len(q)==12 for q in groups.values()):
        gr=[groups[g] for g in sorted(groups)]
        mean=boot(gr,'delta');width=boot(gr,'width');tail=max(z['tail'] for z in og)
        noise=dict(mean=mean,width=width,tail=tail,passed=mean['upper95']<=math.log1p(.002) and width['upper95']<=math.log1p(.002) and tail<=math.log1p(.02))
    else:noise=dict(passed=False)
    fs={k:same(r['A'],r['D']) for k,r in fixed.items()}
    live=[r for r in p.flat if r['kind']=='live']
    assert len(p.flat)==498 and len(live)==336 and len(clocks)==6 and len(og)<=48
    real=all(sound(r) for r in live)
    gates=dict(all_live=real,positive_pairwise_not_worse_and_exact=len(bad)==0,positive_improvement=benefit,
               fixed_off=all(fs.values()),artificial_clock=all(c['ok'] for c in clocks.values()),noise_guard=noise['passed'],
               all_planned=all(sound(r) for r in p.flat))
    counts=collections.Counter(r['status'] for r in p.flat)
    blob=dict(passed=all(gates.values()),gates=gates,no_formal=True,counts=dict(counts),live_max=max(a['wall'] for a in live),
              live_min=min(a['wall'] for a in live),paired=cmp,off_guard=noise,clock=clocks,fixed_equiv=fs,
              positive_bad=bad,q30_choices=sum(r['chosen_q']==30 for r in ds),
              q30_completed_B=sum((pos[i]['B'].get('k6') or {}).get('ready',0) for i in pos),
              q30_completed_D=sum((pos[i]['D'].get('k6') or {}).get('ready',0) for i in pos),
              maxrss_kib_children_including_judges=resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss)
    dump(p.out/'summary.json',blob)
    print(json.dumps(blob,indent=2,sort_keys=True),flush=True)

def main():
    ag=argparse.ArgumentParser()
    ag.add_argument('prepared',type=Path);ag.add_argument('out',type=Path)
    api=ag.parse_args();g,o=api.prepared.resolve(),api.out.resolve()
    assert os.sched_getaffinity(0)=={8}
    assert os.environ.get('K6_SHARED_LOCK')=='held-wide-8', 'runner must be entered under shared flock'
    z=loadcsv(g/'selected.csv');rows={r['case']:r for r in z};assert len(z)==len(rows)==len({r['seed'] for r in z})==96
    raw={};pts={}
    for k,r in rows.items():
        f=g/r['input_path'];b=f.read_bytes()
        assert digest(b)==r['sha256']
        n,c,h,t,d=map(int,b.splitlines()[0].split())
        assert (n,c,h,t,d)==(20,int(r['K']),1000,int(r['T']),int(r['D']))
        assert int(r['eligible'])==(c==6 and t>=16006)
        pts[k]=f;raw[k]=b
    o.mkdir(exist_ok=False)
    p=Pilot(g,o,rows,raw,pts)
    pos={r['case']:{} for r in z if int(r['eligible'])};off={r['case']:{} for r in z if not int(r['eligible'])}
    assert len(pos)==48 and len(off)==48
    # Independent fixed q30 artifacts are never used by the live solver.
    refs={k:p.call(k,'B','fixed-q30',work=1,draw=True) for k in pos}
    for k in pos:
        for a in rows[k]['live_order'].split():pos[k][a]=p.call(k,a,'live-'+a)
    fixes={}
    for k in off:
        fixes[k]={a:p.call(k,a,'fixed-'+a,work=30) for a in 'AD'}
        for label in rows[k]['live_order'].split():off[k][label]=p.call(k,label[0],'live-'+label)
    clocks={}
    for k,r in rows.items():
        if not r['logical_clock']:continue
        applicable=int(r['eligible'])
        a='B' if applicable else 'A';path=(o/(k+'.clock.bin')).resolve()
        default=r['logical_clock']=='off-default'
        one=p.call(k,a,'clock-record',clock='RECORD',tape=path,noarg=default)
        two=p.call(k,a,'clock-'+a+'-replay',clock='REPLAY',tape=path,noarg=default)
        three=p.call(k,'D','clock-D-replay',clock='REPLAY',tape=path,noarg=default)
        c=verify_clock_file(path,[one,two,three]);c['noarg_diagnostic']=default
        if applicable:
            repeat=same(one,two)
            old=all(v.get('trace') is not None and two.get('trace')==v.get('trace') for v in (one,three))
            q=candidate_equal(one,two,three,refs[k])
            D=three.get('k6') or {};B=two.get('k6') or {}
            orig=(B.get('old')==D.get('old')) if (D and B) else False
            act=(three['out_sha']==(refs[k].get('candidate_development',{}).get('out_sha') if D.get('chosen')==30 else two['out_sha']))
            c.update(same_old=old and orig,repeat=repeat,matching_candidate=q,matching_draw=act)
            c['ok']=all(c[t] for t in ('consumption_ok','same_old','repeat','matching_candidate','matching_draw'))
        else:
            c.update(same_old=same(one,two) and same(one,three))
            c['ok']=c['consumption_ok'] and c['same_old']
        clocks[k]=c
        print('clock-proof',k,c['ok'],c['positions'],flush=True)
    summarize(p,pos,off,fixes,refs,clocks)
if __name__=='__main__':main()
