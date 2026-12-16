#!/usr/bin/env python3
import argparse,csv,json,statistics
from pathlib import Path
from collections import defaultdict
p=argparse.ArgumentParser()
p.add_argument('files',type=Path,nargs='+')
p.add_argument('--out',type=Path)
a=p.parse_args()
out={}
for f in a.files:
 d=defaultdict(dict)
 for r in csv.DictReader(f.open()):
  arm=d[r['arm']];assert r['file'] not in arm;arm[r['file']]=r
 ix=set.intersection(*(set(x) for x in d.values()))
 first='old' if 'old' in d else 'incumbent' if 'incumbent' in d else next(iter(d))
 o=d[first]
 t={}
 for name,pred in [('all',lambda n,d,q:True),('D2',lambda n,d,q:d==2),('D3-7',lambda n,d,q:3<=d<8),('D8+',lambda n,d,q:d>=8),
                   ('N>=80',lambda n,d,q:n>=80),('Q<=15N',lambda n,d,q:q<=15*n),('Q>25N',lambda n,d,q:q>25*n)]:
  ids=sorted(i for i in ix if pred(*(int(o[i][z]) for z in ['N','D','Q'])))
  if not ids:continue
  t[name]={};print(f.stem,name,len(ids))
  for arm,m in d.items():
   z=[int(m[i]['score'])-int(o[i]['score']) for i in ids]
   durations=[float(m[i]['sec']) for i in ids]
   t[name][arm]=dict(n=len(ids),absolute=sum(int(m[i]['score']) for i in ids),
     WTL=[sum(v<0 for v in z),sum(v==0 for v in z),sum(v>0 for v in z)],
     delta=sum(z),mean_case_ratio=statistics.mean(int(m[i]['score'])/int(o[i]['score']) for i in ids),
     median_case_ratio=statistics.median(int(m[i]['score'])/int(o[i]['score']) for i in ids),
     drop_largest_improvement=sum(z)-min(0,min(z)),worst_delta=max(z),seconds_total=sum(durations),
     seconds_max=max(durations),seconds_median=statistics.median(durations))
   if name in ('all','D2','D8+'):
    print(arm,t[name][arm]['absolute'],t[name][arm]['WTL'],round(sum(durations),3))
 out[f.stem]=t
if a.out:a.out.write_text(json.dumps(out,indent=2)+'\n')
