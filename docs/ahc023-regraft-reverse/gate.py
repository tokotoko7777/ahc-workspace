#!/usr/bin/env python3
import csv,json,re,statistics,sys
from pathlib import Path
m=Path(sys.argv[1]);cand=sys.argv[2];refs=sys.argv[3:]
assert refs and cand not in refs
sizes={'holdout':80,'stress':32}
answer={}
def fallback(row):
    s=row['metrics']
    if re.search(r'(?:^|\s)(?:fallback|route_fallback)=1(?:\s|$)|\bGATE\s+\d+\s+\d+\s+\d+\s+1(?:\s|$)',s):return True
    q={k:int(v) for k,v in re.findall(r'\b(\w+)=(-?\d+)',s)}
    keys=('tree_area','append_pts','repack_pts','witness_gain')
    if all(k in q for k in (*keys,'area')):
        return sum(q[k] for k in keys)+q.get('inv_gain',0)+q.get('rev_gain',0)!=q['area']
    return False
for n,num in sizes.items():
    d={}
    for v in csv.DictReader((m/(n+'.csv')).open()):
        z=d.setdefault(v['arm'],{});assert v['file'] not in z and v['rep']=='0'
        z[v['file']]=v
    a=d[cand]
    assert len(a)==num and all(sum(int(r['d'])==i for r in a.values())==num//4 for i in range(1,5))
    secs=max(float(x['wall_s'])for x in a.values())
    valid=sum(not fallback(x) for x in a.values())
    q={}
    for name in refs:
        b=d[name];assert b.keys()==a.keys()
        ar,br,dx,rel=[],[],[],[]
        dd={k:0 for k in range(1,5)}
        for k,r in a.items():
            v=b[k];assert v['seed']==r['seed'] and v['input_sha']==r['input_sha']
            s,t=int(r['score']),int(v['score'])
            ar.append(s);br.append(t);dx.append(s-t);rel.append(100*(s-t)/t)
            dd[int(r['d'])]+=s-t
        q[name]=dict(total=sum(ar),baseline=sum(br),delta=sum(dx),drop_best=sum(dx)-max(0,max(dx)),
                     wtl=[sum(i>0 for i in dx),dx.count(0),sum(i<0 for i in dx)],
                     by_d=dd,median_percent=statistics.median(rel),worst_percent=min(rel))
    answer[n]=dict(cases=num,max_runtime=secs,genuine=valid,passes_limits=secs<1.87 and valid==num,comparators=q)
pass_vs={}
for r in refs:
    zz=[q['comparators'][r]for q in answer.values()]
    pass_vs[r]=all(z['delta']>0 and z['drop_best']>0 for z in zz) and sum(z['wtl'][0] for z in zz)>sum(sizes.values())/2
eligible=all(pass_vs.values()) and all(q['passes_limits'] for q in answer.values())
print(json.dumps(dict(candidate=cand,references=refs,eligible=eligible,pass_vs=pass_vs,cohorts=answer),indent=2))
