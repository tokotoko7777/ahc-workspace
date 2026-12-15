#!/usr/bin/env python3
import csv,json,statistics
from collections import defaultdict
from pathlib import Path
root=Path(__file__).resolve().parent
result={}
for kind in ['dev','pilot','pilot-recipe','fixed-trace','held-a','held-b','stress','fraction','hybrid-pilot','portfolio-held','subset-compare']:
    f=root/(kind+'.csv')
    if not f.exists():continue
    arm=defaultdict(dict)
    for s in csv.DictReader(f.open()):
        assert s['file'] not in arm[s['arm']];arm[s['arm']][s['file']]=s
    ref=next(arm[k] for k in ['extra','greedy','old','incumbent','candidate','all'] if k in arm)
    items={}
    for k,v in arm.items():
        keys=sorted(v.keys());assert ref.keys()==v.keys()
        delta=[int(v[i]['cost'])-int(ref[i]['cost']) for i in keys]
        assert all(v[i]['input_sha']==ref[i]['input_sha'] for i in keys)
        x=list(v.values())
        cost=sum(int(a['cost']) for a in x)
        paint=sum(int(a['D'])*(int(a['pours'])-1000) for a in x)
        y=dict(n=len(keys),absolute=cost,paint_cost=paint,color_cost=cost-len(keys)-paint,
               merges=sum(int(a['merges']) for a in x),fractional_cases=sum(int(a['fractional_splits'])>0 for a in x),pours=sum(int(a['pours']) for a in x),
               wall_max=max(float(a['wall_s']) for a in x),
               wall_median=statistics.median(float(a['wall_s']) for a in x),
               cost_ratio=cost/(cost-sum(delta)),wtl_vs_control=[sum(x<0 for x in delta),sum(x==0 for x in delta),sum(x>0 for x in delta)],
               max_loss=max(delta),min_delta=min(delta),worst_case=keys[delta.index(max(delta))])
        for label in ['REFIT','TERMINAL','PAIR','FIXED','DROP']:
            m=[[int(i) for i in q['metrics'].split(label+' ')[1].split(' |')[0].split()]
               for q in x if label+' ' in q['metrics']]
            if m:y[label]=list(map(sum,zip(*m,strict=True)))
        items[k]=y
    result[kind]=items
(root/'paired-summary.json').write_text(json.dumps(result,indent=2)+'\n')
