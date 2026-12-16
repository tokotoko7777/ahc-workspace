#!/usr/bin/env python3
from pathlib import Path
import csv,statistics as st,sys
R=[list(csv.DictReader((Path(x)/'snapshots.csv').open())) for x in sys.argv[1:]]
for title,rows in zip([Path(p).name for p in sys.argv[1:]]+['pooled'],R+[sum(R,[])],strict=True):
 print(title)
 for stage in ('tail20','tail08','terminal'):
  for mode in range(3):
   rs=[v for v in rows if v['snapshot']==stage and int(v['mode'])==mode]
   if not rs:continue
   def vals(k):return [float(v[k])for v in rs]
   def S(k):return round(sum(vals(k)))
   def count(f):return sum(f(v) for v in rs)
   cert=count(lambda x:int(x['certified'])>0);add=count(lambda x:int(x['added'])>0)
   two=count(lambda x:int(x['selected'])>=2)
   advantage=count(lambda x:int(x['multi_score'])<int(x['single_score']))
   gap=count(lambda x:int(x['multi_score'])>int(x['single_score']))
   terminal=count(lambda x:int(x['multi_score'])<int(x.get('unmodified_final_absolute',x['absolute'])))
   print(f"{stage:8} {mode}  n{len(rs):3} options{S('considered'):8} certified {S('certified'):5}({cert:3} cases) "
         f"new {S('added'):4}/{add:3} both {two:3} vsSingle {advantage:3}/{gap:3} "
         f"cost {S('absolute'):,}->{S('single_score'):,}/{S('multi_score'):,} vsFinalW {terminal} "
         f"oneMiss {S('one_missing'):6} CPU ms med {st.median(vals('shadow_cpu_ns'))/1.e6:.4f} max {max(vals('shadow_cpu_ns'))/1.e6:.4f} "
         f"possible squared {S('hindsight_sq_gain'):,} single {S('single_squared_gain'):,} multi {S('multi_squared_gain'):,}.")
