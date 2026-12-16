#!/usr/bin/env python3
import csv,re,statistics as st,sys
from collections import defaultdict
from pathlib import Path
p=Path(sys.argv[1])
for cohort in ('smoke','focus0','natural0','focus1','natural1','high','threshold-focus','threshold-natural'):
 r=p/f'{cohort}.csv'
 if not r.is_file():continue
 tab=defaultdict(dict)
 for z in csv.DictReader(r.open()):tab[z['arm']][z['file']]=z
 def get(z,k):
  s=re.search('(?:^|;)'+k+r' ([^;]+)',z['log'])
  return [float(x)for x in s[1].split()] if s else None
 print(cohort)
 for a,b in [('thresh','post'),('threshFix','postFix'),('merge','merge-postproj'),('merge','merge-passive'),('ranktrade','ranktrade-post')]:
  if a not in tab or b not in tab:continue
  chk=0; changed=0; qact=list()
  for f,z in tab[a].items():
   y=tab[b][f]
   x,v=get(z,'EARLY'),get(y,'EARLY')
   if not x:continue
   assert v and x[:2]==v[:2], (f,x,v,a,b)
   if x[2]!=v[2]:
    assert a=='thresh',(f,x,v,a,b)
    changed+=1;continue
   k1,k2=int(x[0]),int(x[2])
   z1=(p/f'{cohort}_raw'/f"{f}.{a}.0.out").read_bytes().splitlines()
   z2=(p/f'{cohort}_raw'/f"{f}.{b}.0.out").read_bytes().splitlines()
   assert z1[:k1+k2]==z2[:k1+k2],(f,a,b,k1,k2)
   chk+=1;qact.append(k2)
  print(a,b,'identical early tapes',chk,'physical',sum(qact),'time-affected',changed)
 for a,g in tab.items():
  if a not in ('old','more','most','thresh','post','threshFix','postFix','oldHighWork','greed','direct','merge','merge-postproj','ranktrade','ranktrade-post','unified','window','window4','modelwindow','window2Q'):continue
  L=[v for v in g.values() if v['band']!='high']
  if not L:continue
  I=[get(v,'EARLY') for v in L if get(v,'EARLY')]
  C=[get(v,'CERT')for v in L]
  print(a,'n',len(L),'init',sum(int(v['initial'])for v in L),'score',sum(int(v['absolute'])for v in L),'rank',sum(int(x[0])for x in C),
        'early',sum(int(x[2])for x in I),'forced',sum(int(x[1])for x in I),'balance',sum(int(x[2])for x in C),'dummy',sum(int(x[3])for x in C),
        'changed_early',sum(int(x[5])for x in I),'median sec',round(st.median(float(x['seconds'])for x in L),6))
