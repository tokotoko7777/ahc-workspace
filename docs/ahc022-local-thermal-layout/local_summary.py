#!/usr/bin/env python3
import collections,csv,statistics,sys
from pathlib import Path
base=Path(sys.argv[1]) if len(sys.argv)>1 else Path('.')
for label in ('test-a','test-b','stress'):
 d=list(csv.DictReader((base/f'{label}.csv').open()))
 g=collections.defaultdict(dict)
 for x in d:
  assert x['arm'] not in g[x['seed']]
  g[x['seed']][x['arm']]=x
 assert all(len(q)==2 for q in g.values())
 rr=[(q['control'],q['candidate']) for q in g.values()]
 delta=[int(a['absolute'])-int(b['absolute']) for b,a in rr]
 print(label, len(rr), 'W/T/L', [sum(x>0 for x in delta),sum(x==0 for x in delta),sum(x<0 for x in delta)])
 for k in ('absolute','wrong','placement','measure_cost','queries'):
  print(k,sum(int(b[k]) for b,a in rr),sum(int(a[k]) for b,a in rr))
 c=[int(a['absolute'])/int(b['absolute']) for b,a in rr if int(b['S'])>=100]
 print('S>=100 median ratio',statistics.median(c),'seconds max',max(float(a['seconds']) for b,a in rr))
 print('regression',[(a['seed'],a['S'],b['absolute'],a['absolute']) for (b,a),q in zip(rr,delta,strict=True) if q<0])
