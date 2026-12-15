#!/usr/bin/env python3
import csv,sys,statistics as S
from collections import Counter,defaultdict
for f in sys.argv[1:]:
    a=defaultdict(dict)
    for row in csv.DictReader(open(f)):a[row['arm']][row['seed']]=row
    ref=next((r for r in ('blind0','bdev0','dev0','full0') if r in a),next(iter(a)))
    print(f,'relative to',ref)
    for arm,rows in sorted(a.items()):
        t=[float(r['elapsed_ms']) for r in rows.values()]
        d=[int(r['score'])-int(a[ref][k]['score']) for k,r in rows.items() if k in a[ref]]
        print(dict(arm=arm, n=len(rows),steps=sum(int(r['steps']) for r in rows.values()),score=sum(int(r['score']) for r in rows.values()),max_ms=max(t),med_ms=S.median(t),bits=Counter(r.get('bits') or '-' for r in rows.values()),plans=sum(int(r.get('plans') or 0) for r in rows.values()),wtl=[sum(v>0 for v in d),sum(v==0 for v in d),sum(v<0 for v in d)]))
