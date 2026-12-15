#!/usr/bin/env python3
from collections import defaultdict
import csv,sys,statistics as S
for file in sys.argv[1:]:
    x=defaultdict(dict)
    with open(file) as f:
      for r in csv.DictReader(f):x[r['arm']][r['seed']]=r
    first=next((a for a in ('blind0','full0','bdev0','dev0') if a in x),next(iter(x)))
    print(file,first)
    for arm,a in sorted(x.items()):
      t=[int(r['score']) for r in a.values()]
      ds=[int(r['score'])-int(x[first][k]['score']) for k,r in a.items() if k in x[first]]
      ms=[float(r['elapsed_ms']) for r in a.values()]
      work=lambda z:[int(r[z]) for r in a.values() if r.get(z)]
      fmt={'arm':arm,'n':len(t),'raw':sum(t),'median_ms':round(S.median(ms),3),'max_ms':max(ms),
           'graphs':sum(work('graphs')),'pairs':sum(work('pairs')),'switched':sum(work('switched')),'nested':sum(work('nested')),
           'max_expanded':max(int(r['expanded']) for r in a.values())}
      if ds:fmt.update({'range_delta':(min(ds),max(ds)),'w/t/l':[sum(v<0 for v in ds),sum(v==0 for v in ds),sum(v>0 for v in ds)]})
      print(fmt)
