#!/usr/bin/env python3
import argparse,csv,json,statistics as st
from collections import defaultdict,Counter
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('base');p.add_argument('files',nargs='+')
a=p.parse_args()
groups=defaultdict(dict)
for f in a.files:
    for r in csv.DictReader(open(f)):
        key=(int(r['index']),int(r['seed']),r['input_sha256'])
        assert key not in groups[r['arm']], (r['arm'], key)
        groups[r['arm']][key]=r
base=groups[a.base]
print(f'cases={len(base)}')
for arm,v in groups.items():
    assert v.keys()==base.keys(),(arm,len(v),len(base))
    diffs=[int(v[k]['score'])-int(b['score']) for k,b in base.items()]
    sec=[float(x['seconds']) for x in v.values()]
    score=sum(int(x['score']) for x in v.values())
    vals=[(d,k[0]) for d,k in zip(diffs,base)]
    rel=[d/int(b['score']) for d,b in zip(diffs,base.values())]
    dg=defaultdict(list)
    for row in v.values():
        for line in row.get('diagnostics','').split(';'):
            q,*z=line.split() if line else ['']
            if q in {'REGION','DETOUR','GATE','SLAB','REPACK'}:
                dg[q].append([int(y) for y in z])
    print(json.dumps({'arm':arm,'score':score,'delta':sum(diffs),'wtl':[sum(x>0 for x in diffs),sum(x==0 for x in diffs),sum(x<0 for x in diffs)],'range':(min(vals),max(vals)),'relative_range_pct':(100*min(rel),100*max(rel)),'seconds_avg_med_max':(st.mean(sec),st.median(sec),max(sec)),'diag_sum':{q:[sum(z) for z in zip(*v)] for q,v in dg.items()}},ensure_ascii=False))
