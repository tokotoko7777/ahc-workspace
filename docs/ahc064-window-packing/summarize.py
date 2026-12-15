#!/usr/bin/env python3
from collections import defaultdict
import csv,sys,statistics as S
for file in sys.argv[1:]:
    x=defaultdict(dict)
    with open(file) as f:
      for r in csv.DictReader(f):x[r['arm']][r['seed']]=r
    first='dev0' if 'dev0' in x else next(iter(x))
    print(file,first)
    for arm,a in x.items():
      t=[int(r['turns']) for r in a.values()];sc=[int(r['score']) for r in a.values()]
      ds=[int(r['turns'])-int(x[first][k]['turns']) for k,r in a.items()]
      n=[int(r['traces']) for r in a.values() if r.get('traces')];ms=[float(r['elapsed_ms']) for r in a.values()]
      key={'arm':arm,'n':len(t),'turns':sum(t),'score':sum(sc),'win/tie/loss':[sum(v<0 for v in ds),sum(v==0 for v in ds),sum(v>0 for v in ds)],'min/max_delta':[min(ds),max(ds)],'max_ms':max(ms),'traces_median':S.median(n) if n else None,'drain_win':sum(int(r.get('mode') or 0)>0 for r in a.values())}
      print(key)
