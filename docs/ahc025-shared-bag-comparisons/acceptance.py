#!/usr/bin/env python3
"""Predeclared heldout/scoring gate, ignoring any historical contest data."""
import argparse,csv,json,statistics
from collections import defaultdict
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('directory',type=Path,help='contains gate-*.csv')
p.add_argument('out',type=Path)
a=p.parse_args()
out={}
expected={'holdout':96,'natural-hold':108,'stress':48,'low-guard':30,'timing':72}
for phase,n in expected.items():
    f=a.directory/f'gate-{phase}.csv'
    arms=defaultdict(dict)
    for r in csv.DictReader(f.open()):
        assert r['file'] not in arms[r['arm']]
        arms[r['arm']][r['file']]=r
    assert len(arms['old'])==n and all(set(v)==set(arms['old']) for v in arms.values())
    res={}
    cand=arms['candidate']
    for arm,ys in arms.items():
        if arm=='candidate':continue
        stats=[]
        for file,x in cand.items():
            y=ys[file];assert x['input_sha256']==y['input_sha256']
            stats.append((file,int(x['score'])-int(y['score']),float(x['sec']),int(x['score'])/int(y['score'])))
        diff=[v[1] for v in stats]
        res[arm]=dict(absolute=sum(int(r['score']) for r in ys.values()),difference=sum(diff),
                      win_tie_loss=[sum(x<0 for x in diff),sum(x==0 for x in diff),sum(x>0 for x in diff)],
                      without_best_win=sum(diff)-min(0,min(diff)),worst_delta=max(diff),
                      worst_cases=sorted(stats,key=lambda x:-x[1])[:5],
                      median_case_ratio=statistics.median(v[-1] for v in stats),
                      total_seconds=sum(float(r['sec']) for r in ys.values()),
                      max_seconds=max(float(r['sec']) for r in ys.values()))
    out[phase]=dict(n=n,candidate_absolute=sum(int(r['score']) for r in cand.values()),
        max_seconds=max(float(r['sec']) for r in cand.values()),
        median_seconds=statistics.median(float(r['sec']) for r in cand.values()),
        candidate_seconds_total=sum(float(r['sec']) for r in cand.values()),comparators=res)
    if phase=='low-guard':
        assert res['old']['win_tie_loss']==[0,n,0]
        assert all(cand[i]['output_sha256']==r['output_sha256'] for i,r in arms['old'].items())
        assert all(r['strict_sec'] for v in arms.values() for r in v.values())
    if phase not in ('low-guard','timing'):
        assert {'old','old_more','legacy48'}<=set(arms)
        assert all(t['difference']<0 and t['without_best_win']<0 for t in res.values()),(phase,res)
    assert out[phase]['max_seconds']<1.85,(phase,out[phase])
out['decision']='PASS'
a.out.write_text(json.dumps(out,indent=2)+'\n')
print('\n'.join((f'{k}: candidate={v["candidate_absolute"]}, max={v["max_seconds"]}, versus={[ (a,t["absolute"],t["win_tie_loss"]) for a,t in v["comparators"].items()]}' for k,v in out.items() if isinstance(v,dict))))
