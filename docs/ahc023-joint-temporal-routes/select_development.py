#!/usr/bin/env python3
"""Pick one candidate using only completed development arms, before held opens."""
from pathlib import Path
import argparse,csv,json
p=argparse.ArgumentParser()
p.add_argument('dev3',type=Path);p.add_argument('dev5',type=Path)
q=p.parse_args()
def load(path,n):
    a={}
    for r in csv.DictReader(path.open()):
        rec=a.setdefault(r['arm'],{})
        assert r['file'] not in rec
        rec[r['file']]=r
    assert all(len(m)==n for m in a.values())
    return a
def summary(a,x,y):
    A,B=a[x],a[y];assert A.keys()==B.keys()
    diff=[]
    for k,r in A.items():
        s=B[k];assert r['input_sha']==s['input_sha']
        diff.append(int(r['score'])-int(s['score']))
    ret=dict(n=len(diff),delta=sum(diff),drop_best=sum(diff)-max(0,max(diff)),
             win=sum(v>0 for v in diff),tie=diff.count(0),loss=sum(v<0 for v in diff))
    ret['stable']=ret['delta']>0 and ret['drop_best']>0 and ret['win']>=ret['loss']
    return ret
a,b=load(q.dev3,40),load(q.dev5,20)
arms={}
for who in ('near','wide'):
    allsets={}
    for cohort,z in [('dev3',a),('dev5',b)]:
        allsets[cohort]={ref:summary(z,who,ref) for ref in ('index_long','longtail')}
    arms[who]=allsets
ok=[k for k,v in arms.items() if all(z['stable'] for x in v.values() for z in x.values())]
if ok:
    chosen=max(ok,key=lambda k:sum(k3['drop_best'] for k1 in arms[k].values() for k3 in k1.values()))
else:
    alt=[summary(u,'longtail','index_long') for u in (a,b)]
    chosen='longtail' if all(q['stable'] for q in alt) else 'index_long'
print(json.dumps(dict(chosen=chosen,stable_structure=ok,all_arms=arms,
                      investment_vs_extra=[summary(u,'longtail','index_long') for u in (a,b)]),indent=2))
