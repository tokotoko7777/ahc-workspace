#!/usr/bin/env python3
import csv,json,sys,statistics,collections
from pathlib import Path
d=Path(sys.argv[1])
raw=list(csv.DictReader((d/'k5-plane-timed.csv').open()))
work=list(csv.DictReader((d/'k5-plane-work.csv').open()))
assert len(raw)==300 and len(work)==60
def stats(z):
    w=[int(x['wall_ns'])*1e-6 for x in z]
    c=[float(x['cpu_s'])*1000 for x in z]
    med=statistics.median
    return dict(n=len(w),wall_ms_median=med(w),wall_ms_min=min(w),wall_ms_max=max(w),cpu_ms_median=med(c),cpu_ms_min=min(c),cpu_ms_max=max(c))
for i in range(6):
    bins=[x for x in raw if int(x['case'])==i]
    assert len(bins)==50 and len(set(x['checksum'] for x in bins))==1
    assert set(collections.Counter((x['order'],x['arm']) for x in bins).values())=={2}
arms=[]
for a in range(5):
    ar=[x for x in raw if int(x['arm'])==a]
    w=[x for x in work if int(x['arm'])==a]
    m=dict(arm=a,all=stats(ar),old=stats([x for x in ar if int(x['case'])<3]),fresh=stats([x for x in ar if int(x['case'])>=3]),
           by_case={i:stats([x for x in ar if int(x['case'])==i]) for i in range(6)},counts={})
    for q in (19,38):
        z=[x for x in w if int(x['q'])==q];assert len(z)==6
        m['counts'][q]={k:sum(int(x[k]) for x in z) for k in ('targets','pairs','inner','plane_drop','plane_zero','plane_saved','interval_tests','interval_empty','interval_saved','seeded')}
    arms.append(m)
s0=arms[0]['all']['wall_ms_median']
for m in arms:m['median_speedup']=s0/m['all']['wall_ms_median']
assert all(arms[4]['by_case'][i]['wall_ms_median']<arms[0]['by_case'][i]['wall_ms_median'] for i in range(6))
print(json.dumps(arms,indent=2))
