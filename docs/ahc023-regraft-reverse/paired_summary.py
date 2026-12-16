#!/usr/bin/env python3
import argparse,csv,json,re,statistics
from collections import defaultdict,Counter
from pathlib import Path

p=argparse.ArgumentParser()
p.add_argument('csv',type=Path);p.add_argument('reference')
p.add_argument('--candidate');p.add_argument('--full',type=int)
p.add_argument('--out',type=Path);a=p.parse_args()
table=defaultdict(dict)
for r in csv.DictReader(a.csv.open()):
    key=r['file'],int(r['rep'])
    assert key not in table[r['arm']]
    assert int(r['score'])%25==0
    table[r['arm']][key]=r
ref=table[a.reference]
selected=[a.candidate] if a.candidate else list(table)
keys=sorted(set.intersection(set(ref),*(set(table[k]) for k in selected)))
if a.full is not None:
    assert len(keys)==a.full and all(len(table[k])==a.full for k in selected)
assert keys
def stat(k,subset):
    v=table[k]
    R=[ref[x] for x in subset];T=[v[x] for x in subset]
    if not T:return dict(cases=0)
    assert all(x['input_sha']==y['input_sha'] and x['seed']==y['seed'] for x,y in zip(R,T))
    change=[int(x['score'])-int(y['score']) for x,y in zip(T,R)]
    wtl=[sum(i>0 for i in change),change.count(0),sum(i<0 for i in change)]
    base=sum(int(i['score']) for i in R);delta=sum(change)
    wall=[float(x['wall_s']) for x in T];cpu=[float(x['cpu_s']) for x in T]
    m=Counter()
    for r in T:
        m.update({k:int(v) for k,v in re.findall(r'(\w+)=(\d+)',r['metrics'])})
    harm=[(t['seed'],int(t['d']),int(t['score']),int(r['score']),300000 if not int(r['score']) else round(1e6*(int(t['score'])-int(r['score']))/int(r['score'])))
          for t,r in zip(T,R)]
    return dict(cases=len(T),score=base+delta,reference=base,delta=delta,delta_without_best=delta-max(0,max(change)),
                wtl=wtl, worst_points=min(change),worst=sorted(harm,key=lambda h:h[-1])[:3],
                min_per_case_relative=round(min(h[-1] for h in harm)/10000,5),
                median_case_relative=statistics.median(h[-1] for h in harm)/10000,
                maximum_wall=max(wall),median_wall=statistics.median(wall),total_cpu=sum(cpu),
                identical_output=sum(t['output_sha']==r['output_sha'] for t,r in zip(T,R)),metrics=dict(m))
out={'reference':a.reference,'rows':len(keys),'arms':{}}
for k in selected:
    out['arms'][k]=stat(k,keys)|dict(
         by_d={j:stat(k,[x for x in keys if int(ref[x]['d'])==j]) for j in range(1,5)},
         by_supply={h:stat(k,[x for x in keys if lo<=int(ref[x]['supply'])<hi]) for h,lo,hi in [('low',0,52500),('mid',52500,68500),('high',68500,10**9)]})
s=json.dumps(out,indent=2)+'\n'
if a.out:a.out.write_text(s)
else:print(s,end='')
