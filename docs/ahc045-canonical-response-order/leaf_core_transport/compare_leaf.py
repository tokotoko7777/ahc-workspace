#!/usr/bin/env python3
import argparse,gzip,json,subprocess,sys,time
from pathlib import Path
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'subtree_crossover'))
from compare_relay import cohort, exact_tree, read_tape, sha

def run(D, entry):
    c,origin,hist,name=entry
    req,prefix,sz,d,rec=read_tape(D,entry)
    t=time.monotonic()
    v=subprocess.run([here/'replay'],input=req,stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=60,check=True)
    elapsed=time.monotonic()-t
    lines=iter(v.stdout.splitlines())
    for q in prefix:
        a,*b=next(lines).split()
        assert a==b'?' and tuple(map(int,b))==(len(q),*q)
    head=next(lines).split(); assert head[0]==b'BEGIN'
    n,m,cores,leaves,offers,prep=map(int,head[1:]); assert n==sum(sz) and m==len(sz)
    readgroup=lambda:[tuple(map(int,next(lines).split()))for _ in range(m)]
    original=readgroup()
    assert sorted(v for g in original for v in g)==list(range(n)) and list(map(len,original))==sz
    memo={}
    def value(g):
        z=tuple(sorted(g))
        if z not in memo:memo[z]=exact_tree(z,d)
        return memo[z]
    base=sum(map(value,original))
    arms=[]
    for z in range(3):
        a,i,k,moved,stop,work,cpu,attachment,predicted=next(lines).split()
        assert a==b'ARM' and int(i)==z
        g=readgroup()
        assert sorted(v for u in g for v in u)==list(range(n)) and list(map(len,g))==sz
        assert sum(len(set(x)-set(y))for x,y in zip(original,g,strict=True))==int(moved)
        if not int(moved):assert g==original
        true=sum(map(value,g))
        arms.append(dict(cycles=int(k),moved=int(moved),stopped=bool(int(stop)),work=int(work),
            phase_cpu_ns=int(cpu),attach_gain=float(attachment),proxy_gain=float(predicted),
            true_bound=true,true_delta=true-base, groups=g))
    assert next(lines,None) is None
    return dict(name=name,origin=origin,sha=c['sha256'],prefix_sha=sha(req),trace_sha=sha(v.stdout),
        natural=not c.get('flags'),L=int(c['L']),M=m,prefix=len(prefix),canonical_reply=rec['canonical_reply'],cores=cores,leaves=leaves,offers=offers,
        prep_cpu_ns=prep,wall=elapsed,original_bound=base,arms=arms)

def assess(rows):
    size=len(rows)
    costs=[sum(r['original_bound'] for r in rows)]+[sum(r['arms'][g]['true_bound']for r in rows)for g in range(3)]
    all_scores=[(r['original_bound'],*(z['true_bound']for z in r['arms']))for r in rows]
    info={}
    for a,b in [(0,1),(0,2),(0,3),(1,2),(1,3),(2,3)]:
        diff=[s[b]-s[a]for s in all_scores]
        frac=[100*x/z[a]for x,z in zip(diff,all_scores,strict=True)]
        i=max(range(size),key=lambda j:frac[j])
        info[f'{a}->{b}']=dict(delta=sum(diff),pct=100*sum(diff)/costs[a],leave_one=sum(diff)-min(diff),
            wins=sum(d<0 for d in diff),ties=diff.count(0),losses=sum(d>0 for d in diff),
            max_worse=frac[i],worst_case=rows[i]['name'])
    return dict(cases=size,costs=costs,paired=info,leaves=sum(r['leaves']for r in rows),
        moved=[sum(r['arms'][g]['moved']for r in rows)for g in range(3)],
        cycles=[sum(r['arms'][g]['cycles']for r in rows)for g in range(3)],
        stops=[sum(r['arms'][g]['stopped']for r in rows)for g in range(3)],
        cpu_ns=[sum(r['arms'][g]['phase_cpu_ns']for r in rows)for g in range(3)],
        prep=sum(r['prep_cpu_ns']for r in rows),work=[sum(r['arms'][g]['work']for r in rows)for g in range(3)])

def main():
    p=argparse.ArgumentParser()
    p.add_argument('root',type=Path);p.add_argument('--freeze',action='store_true')
    a=p.parse_args()
    cases=list(cohort(a.root))
    mf=[dict(entry=c,origin=o,trial=t,name=n)for c,o,t,n in cases]
    if a.freeze:
        (here/'EXISTING_COHORT43.json').write_text(json.dumps(mf,indent=2)+'\n')
        print(len(cases),sha((here/'EXISTING_COHORT43.json').read_bytes()));return
    assert mf==json.loads((here/'EXISTING_COHORT43.json').read_bytes())
    # Each verified case is an atomic checkpoint, safe across environment reconnects.
    rdir=here/'runs';rdir.mkdir(exist_ok=True)
    bin_sha=sha((here/'replay').read_bytes())
    z=[]
    for d in cases:
        prefix=d[3]
        part=rdir/(prefix+'.json')
        row=None
        if part.exists():
            q=json.loads(part.read_bytes())
            if q['sha']==d[0]['sha256'] and q['bin_sha']==bin_sha:row=q
        if row is None:
            row=run(a.root,d);row['bin_sha']=bin_sha
            stage=part.with_suffix('.tmp')
            stage.write_text(json.dumps(row)+'\n')
            stage.replace(part)
        z.append(row)
        print(row['name'],row['cores'],row['leaves'],row['offers'],row['original_bound'],
            [m['true_bound']for m in row['arms']],[m['moved']for m in row['arms']],flush=True)
    summary={}
    for tag,test in [('all',lambda x:True),('lowL',lambda x:x['L']<=6),('wideL',lambda x:x['L']>6),
            ('natural',lambda x:x['natural']),('stress',lambda x:not x['natural']),
            ('eligible',lambda x:x['cores']>=2)]:
        rows=[r for r in z if test(r)]
        if rows:
            summary[tag]=assess(rows);print(tag,summary[tag])
    full=dict(cases=z,summary=summary)
    with gzip.open(here/'LEAF43_FULL.json.gz','wt',compresslevel=6)as f:json.dump(full,f)
    for row in z:
        for arm in row['arms']:arm.pop('groups')
    (here/'LEAF43_THIN.json').write_text(json.dumps(full,indent=2)+'\n')
if __name__=='__main__':main()
