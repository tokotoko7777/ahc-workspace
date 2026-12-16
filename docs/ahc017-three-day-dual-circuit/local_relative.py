#!/usr/bin/env python3
"""Local normalization for diagnosis only; never substitute for historical standings."""
from pathlib import Path
import argparse,csv,json,random,statistics
p=argparse.ArgumentParser()
p.add_argument('csv',nargs='+',type=Path);p.add_argument('--reference',default='old')
p.add_argument('--out',type=Path)
a=p.parse_args()
out={}
for f in a.csv:
    cases={}
    for r in csv.DictReader(f.open()):cases.setdefault((r['file'],r['rep']),{})[r['arm']]=r
    roster=sorted(next(iter(cases.values())))
    assert all(sorted(v)==roster for v in cases.values())
    normalized={k:[] for k in roster}
    for row in cases.values():
        mn=min(int(v['score']) for v in row.values())
        for k,r in row.items():
            val=int(r['score'])
            normalized[k].append((2*10**9*mn+val)//(2*val))
    res={}
    for k,x in normalized.items():
        diff=[i-j for i,j in zip(x,normalized[a.reference])]
        mean=statistics.mean(diff)
        rnd=random.Random(17)  # same bootstrap draw pattern for all model arms
        boot=sorted(sum(rnd.choice(diff) for j in diff)/len(diff) for _ in range(20000))
        res[k]=dict(points=sum(x),delta_from_reference=sum(diff),mean_case_delta=mean,
            bootstrap_mean_ci95=[boot[500],boot[-501]],measured_after_most_improved=sum(diff)-max(0,max(diff)))
    out[f.stem]=dict(roster=roster,cohort_cases=len(cases),local_not_historical=True,scores=res)
text=json.dumps(out,indent=2)+'\n'
if a.out: a.out.write_text(text)
else: print(text,end='')
