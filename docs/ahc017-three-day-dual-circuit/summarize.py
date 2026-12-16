#!/usr/bin/env python3
"""Compute case-paired comparisons: positive improvement means smaller discomfort."""
import argparse,csv,json,math,statistics
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('csv',nargs='+',type=Path);p.add_argument('--reference',default='old')
p.add_argument('--json',type=Path);a=p.parse_args()
def num(x):return float(x)
def summarize(rows,ref,alt):
    keys=[k for k,v in rows.items() if ref in v and alt in v]
    assert keys
    old,now=[rows[k][ref] for k in keys],[rows[k][alt] for k in keys]
    for x,y in zip(old,now):
        assert x['input_sha']==y['input_sha'] and x['seed']==y['seed']
        assert x['disconnected']==y['disconnected']=='0'
    original=[int(x['score']) for x in old];candidate=[int(x['score']) for x in now]
    scores={k:u-v for k,u,v in zip(keys,original,candidate)}
    ratios={k:v/u-1 for k,u,v in zip(keys,original,candidate)}
    vals=list(scores.values())
    order=sorted(scores,key=scores.get)
    cpu,w=[[sum(num(x[key]) for x in arm) for arm in (old,now)] for key in ('cpu','wall')]
    mx=max(num(x['wall']) for x in now)
    return dict(cases=len(keys),score=[sum(original),sum(candidate)],improvement=sum(vals),improvement_pct=100*sum(vals)/sum(original),
        wtl=[sum(x>0 for x in vals),sum(x==0 for x in vals),sum(x<0 for x in vals)],without_largest_gain=sum(vals)-max(0,max(vals)),
        worst_ratio=max(ratios.values()),cpu=cpu,total_wall=w,max_candidate_s=mx,
        identical=sum(x['out_sha']==y['out_sha'] for x,y in zip(old,now)),
        worst=[[k,scores[k]] for k in order[:4]],best=[[k,scores[k]] for k in order[:-5:-1]])
out={}
for f in a.csv:
    with f.open() as h: lines=list(csv.DictReader(h))
    rows={}; all_arms=[]
    for r in lines:
        arm=r['arm']
        if arm not in all_arms:all_arms.append(arm)
        case=rows.setdefault(r['file']+':'+r['rep'],{})
        assert arm not in case;case[arm]=r
    assert all(set(v)==set(all_arms) for v in rows.values())
    out[f.stem]={arm:dict(overall=summarize(rows,a.reference,arm),
                           case_groups={str(i):summarize({k:v for k,v in rows.items() if int(v[arm]['bucket'])==i},a.reference,arm)
                                        for i in range(6) if any(int(v[arm]['bucket'])==i for v in rows.values())})
                 for arm in all_arms if arm!=a.reference}
if a.json:a.json.write_text(json.dumps(out,ensure_ascii=False,indent=2)+'\n')
else:print(json.dumps(out,ensure_ascii=False,indent=2))
