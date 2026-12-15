#!/usr/bin/env python3
"""Separate Counter-based check of archived per-case rounding and own published rows."""
import csv,json,sys
from collections import Counter
from pathlib import Path
from statistics import median
from benchmark import sha
from audit_official import HASHES,P,N

csvpath,docs,summary=map(Path,sys.argv[1:])
assert sha(csvpath)==HASHES['historical']
v=[]
for f in sorted(docs.glob('official-*.csv')):
    block=list(csv.DictReader(f.open()))
    assert len(block)==200
    v+=block
assert len(v)==len({x['input_sha256'] for x in v})==N
assert [x['case'] for x in v]==[f'{i:04d}' for i in range(N)]
with csvpath.open() as f:
    it=csv.reader(f)
    assert next(it)[:2]==['rank_min','1000000000']
    histories=[list(map(int,t[1:])) for t in it]
assert len(histories)==P and all(len(z)==N for z in histories)
def num(u,n):
    q,r=divmod(u,n)
    return q+(2*r>=n)
summary=json.load(summary.open())
acc=Counter()
new_min=0
for a,h in zip(v,zip(*histories)):
    freq=Counter(x for x in h if x>=0)
    for mode in ('old','new'):
        b=int(a[mode+'_cost'])
        lo=sum(n for x,n in freq.items() if x<b)
        eq=freq[b]
        value=num(10**9*(2*P-2*lo-eq),2*P)
        assert value==int(a[mode+'_relative'])
        acc[mode]+=value
        if mode=='new':
            shared=num(10**9*(2*(P+1)-2*lo-eq),2*(P+1))
            assert shared==int(a['new_shared'])
            acc['shared']+=shared
            new_min+=lo==0 and eq==0
the_olds=sum(int(x['old_cost']) for x in v)
assert the_olds==summary['old_raw']==586403135
assert acc['old']==summary['old_fixed']['self']==1189793908234
assert acc['new']==summary['new_fixed']['self']
assert acc['shared']==summary['new_shared']['self']
assert new_min==summary['new_case_minimums']
groups={'all':lambda a:True,
        'density<=45%':lambda a:20*int(a['M'])<=9*int(a['N'])**2,
        'density45–60%':lambda a:20*int(a['M'])>9*int(a['N'])**2 and 5*int(a['M'])<3*int(a['N'])**2,
        'density>=60%':lambda a:5*int(a['M'])>=3*int(a['N'])**2}
for c in range(3,8):
    groups[f'C={c}']=lambda a,c=c:int(a['C'])==c
for label,test in groups.items():
    q=[r for r in v if test(r)]
    old=[int(r['old_cost'])for r in q];new=[int(r['new_cost'])for r in q]
    d=[a-b for a,b in zip(old,new)]
    errors=sum(int(r['new_errors']) for r in q);missing=sum(int(r['new_missing']) for r in q)
    print(f"{label}: n={len(q)} old={sum(old)} new={sum(new)} improvement={sum(d)/sum(old):.3%} "
          f"{sum(x>0 for x in d)}W/{d.count(0)}T/{sum(x<0 for x in d)}L median={median(d):g} "
          f"new_errors={errors} new_missing={missing} perfect={sum(int(r['new_errors'])==int(r['new_missing'])==0 for r in q)}")
print('All 2000 archived ranks recomputed independently; frozen old fully reproduced.')
