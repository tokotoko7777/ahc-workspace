#!/usr/bin/env python3
"""Recover unrounded improvement and a ±1 proof for base integer scores."""
import csv,json,math,sys
from collections import defaultdict
from pathlib import Path
root=Path(sys.argv[1]); mode=sys.argv[2]
if mode=='pair':
    active=('exact','direct')
    shadows=()
elif mode=='cover':
    active=('pair','tri')
    shadows=('pairshadow','trishadow')
else:raise SystemExit(2)
out=defaultdict(list)
for p in sorted((root/'results').glob('*/cases.csv')):
    rows={r['arm']:r for r in csv.DictReader(p.open())}
    hard=int(rows['hard']['score'])
    for arm in active+shadows:
        r=rows[arm];m=dict(v.split('=',1) for v in r['metrics'].split() if '=' in v)
        n,d=int(r['N']),int(r['D'])
        gain=int(m['pair_true_gain']);den=n*(n-1)*d
        delta_floor=(gain*1000)//den
        delta_ceil=(gain*1000+den-1)//den
        assert gain>=0 and delta_floor<=delta_ceil<=delta_floor+1
        score=int(r['score'])
        if arm in active:
            base=[score+delta_floor,score+delta_ceil]
            after=[score,score]
        else:
            base=[score,score];after=[score-delta_ceil,score-delta_floor]
        out[arm].append(dict(file=r['file'],n=n,d=d,improvement_exact=[gain*1000,den],
            adoption_count=int(m['pair_accept']),before_abs_range=base,after_abs_range=after,hard=hard))
z={}
for arm,rows in out.items():
    z[arm]=dict(rows=rows,
      gain=sum(a/b for a,b in (r['improvement_exact'] for r in rows)),
      baseline_range=[sum(r['before_abs_range'][i] for r in rows) for i in range(2)],
      after_range=[sum(r['after_abs_range'][i] for r in rows) for i in range(2)],
      hard=sum(r['hard'] for r in rows))
print(json.dumps(z,indent=2))
