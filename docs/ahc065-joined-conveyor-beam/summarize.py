#!/usr/bin/env python3
import csv,sys,statistics as S
from collections import defaultdict
for file in sys.argv[1:]:
    x=defaultdict(dict)
    with open(file) as f:
      for r in csv.DictReader(f):x[r['arm']][r['seed']]=r
    first=next((a for a in ('blind0','full0','dev0','geom0') if a in x),next(iter(x)))
    print(file,first)
    for arm,a in sorted(x.items()):
      t=[int(r['turns']) for r in a.values()];sc=[int(r['score']) for r in a.values()]
      ds=[int(r['turns'])-int(x[first][k]['turns']) for k,r in a.items() if k in x[first]]
      ms=[float(r['elapsed_ms']) for r in a.values()]
      count=lambda key:{k:sum(str(k)==r.get(key) for r in a.values()) for k in sorted(set(int(v[key]) for v in a.values() if v.get(key)))}
      n={'arm':arm,'n':len(t),'turns':sum(t),'score':sum(sc),'vs w/t/l':[sum(v<0 for v in ds),sum(v==0 for v in ds),sum(v>0 for v in ds)],'median_ms':round(S.median(ms),3),'max_ms':max(ms),'method':count('method'),'profile':count('profile')}
      if ds:n['range_delta']=(min(ds),max(ds))
      print(n)
