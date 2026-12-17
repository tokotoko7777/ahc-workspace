#!/usr/bin/env python3
"""Post-run summaries. The exploratory sampling intervals are not adoption rules."""
from pathlib import Path
import csv,json,sys,statistics as s,random
from collections import defaultdict,Counter
d=Path(sys.argv[1])
phase=sys.argv[2]
assert phase in ('front','holdout')
if phase=='front':
    samples=sorted(d.glob('front*/cases.csv'))
    choices=('old','adapt','strong','shadow','proxy','root','eps','tactic')
    pairs=[(a,'strong') for a in choices if a!='strong']+[('eps','old'),('root','proxy')]
else:
    assert (d/'gate.json').exists()
    samples=sorted((d/'runs').glob('*/cases.csv'))
    choices=('old','adapt','strong','shadow','more','candidate')
    pairs=[('candidate',a) for a in choices[:-1]]+[('shadow','strong')]
table=defaultdict(dict)
for path in samples:
    meta=json.loads(path.with_name('meta.json').read_text())
    assert meta['locked'] and list(meta['arms'])==list(choices) and len(meta['cpu'])==1
    split=phase if phase=='front' else path.parent.name.split('-')[0]
    for row in csv.DictReader(path.open()):
        assert row['rep']=='0'
        dest=table[(split,row['file'])]
        assert row['arm'] not in dest
        dest[row['arm']]=row
assert len(table)==(32 if phase=='front' else 77)
for case in table.values():
    assert set(case)==set(choices)
    assert {int(t['order']) for t in case.values()}==set(range(len(choices)))
    assert len({(t['seed'],t['M'],t['U']) for t in case.values()})==1
def cohort(lo,hi,split=None):
    return [(k,v) for k,v in sorted(table.items()) if lo<=int(v['old']['M'])<=hi and (not split or split==k[0])]
def compare(a,b,group):
    values=[(int(z[a]['score']),int(z[b]['score'])) for k,z in group]
    dif=[x-y for x,y in values]
    rat=[x/y-1 for x,y in values]
    worst=group[dif.index(min(dif))]
    wk,z=worst
    return {'n':len(values),'gain':sum(dif)/sum(y for x,y in values),
        'wtl':[sum(x>0 for x in dif),dif.count(0),sum(x<0 for x in dif)],
        'without_best':sum(dif)-max(dif),'median':s.median(rat),
        'geom':s.geometric_mean(1+x for x in rat)-1,
        'equal_tape':sum(z[a]['moves']==z[b]['moves'] for k,z in group),
        'worst':[wk,int(z['old']['M']),int(z['old']['U']),min(dif)]}
def interval(a,b,group,B=5000):
    # Reuse a seed across comparisons, pairing the arms within each game.
    # Diagnostic only: fixed stress strata are heterogeneous and chosen by design.
    rng=random.Random(43117)
    blocks=defaultdict(list)
    for (split,file),z in group:
        blocks[split].append((int(z[a]['score']),int(z[b]['score'])))
    values=[]
    for _ in range(B):
        x=y=0
        for block in blocks.values():
            for p,q in rng.choices(block,k=len(block)):
                x+=p;y+=q
        values.append(x/y-1)
    q=s.quantiles(values,n=40,method='inclusive')
    return [q[0],q[-1]]
def timing(a,group):
    rows=[z[a] for k,z in group]
    time=[float(r['wall']) for r in rows]
    tele=[tuple(map(int,r['telemetry'].split())) for r in rows if r['telemetry']]
    return {'n':len(rows),'score':sum(int(r['score']) for r in rows),
        'wall_sum':sum(time),'wall_median':s.median(time),'wall_max':max(time),
        'visits':sum(v[0] for v in tele) if tele else None,
        'shortfalls':sum(v[3] for v in tele) if tele else None,
        'affected':sum(v[3]>0 for v in tele) if tele else None}
groups={'multi':cohort(3,8),'small':cohort(3,4),'large':cohort(5,8)}
if phase=='holdout':
    groups.update(two=cohort(2,2),natural=cohort(3,8,'natural'),stress=cohort(3,8,'stress'))
obj={'arms':{k:{a:timing(a,g) for a in choices} for k,g in groups.items()},
     'pairs':{a+'-'+b:{k:compare(a,b,g) for k,g in groups.items()} for a,b in pairs}}
for a,b in pairs:
    obj['pairs'][a+'-'+b]['multi']['resample_interval']=interval(a,b,groups['multi'])
json.dump(obj,sys.stdout,indent=2,ensure_ascii=False)
print()
