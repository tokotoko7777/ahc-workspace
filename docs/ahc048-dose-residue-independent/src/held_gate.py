#!/usr/bin/env python3
"""Apply the written pre-result AHC048 independent gate to the complete ledger."""
import argparse,csv,json,statistics,hashlib,re
from collections import defaultdict
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('ledger',type=Path)
p.add_argument('--protocol',type=Path,default=Path('stage/HOLDOUT_PROTOCOL.md'))
a=p.parse_args()
assert hashlib.sha256(a.protocol.read_bytes()).hexdigest()=='bd681282cb750ad62699be326d11e90a2ee30d72e3770f5fa9145b2a0a893188'
rows=list(csv.DictReader(a.ledger.open(),delimiter='\t'));assert len(rows)==144
by=defaultdict(dict)
for r in rows:
 k=(r['cohort'],r['case']);assert r['arm'] not in by[k]
 by[k][r['arm']]=r
for k,v in by.items():
 assert set(v)=={'old','shadow','residue'} and len({r['seed'] for r in v.values()})==1
 assert all(int(r['ops'])<=int(r['T']) and int(r['pours'])>=1000 for r in v.values())
 assert all(int(r['cost'])>0 for r in v.values())
 assert all(re.search(r'\bactual (\d+)\s',r['comment'])[1]==r['cost'] for r in v.values())
assert len(by)==48 and len({v['old']['seed'] for v in by.values()})==48
def group(prefix):
 return [(k,v) for k,v in by.items() if k[0].startswith(prefix)]
groups={'all':list(by.items()),'natural':group('held-nat'),'expensive':group('held-exp'),'short':group('held-short')}
assert [len(v) for v in groups.values()]==[48,36,6,6]
def s(items,arm):
 g=[rs[arm] for _,rs in items]
 abs_total=sum(int(r['cost']) for r in g)
 paint=sum((int(r['pours'])-1000)*int(r['D']) for r in g)
 return {'cases':len(g),'absolute':abs_total,'material':paint,'color':abs_total-paint-len(g),
    'pours':sum(int(r['pours']) for r in g),'operations':sum(int(r['ops']) for r in g),
    'max_wall':max(float(r['wall']) for r in g),'mean_cpu':statistics.mean(float(r['cpu']) for r in g),
    'fraction_used':sum('use_fraction 1' in r['comment'] for r in g),
    'selected':sum('selected 1' in r['comment'] for r in g)}
checks={}
report={}
for name,g in groups.items():
 summary={arm:s(g,arm) for arm in ('old','shadow','residue')}
 summary['same-output-all']=sum(len({r['sha256'] for r in rs.values()})==1 for _,rs in g)
 summary['old-shadow-byte-equal']=sum(rs['old']['sha256']==rs['shadow']['sha256'] for _,rs in g)
 for ref in ('old','shadow'):
  a0=summary[ref]['absolute']; a1=summary['residue']['absolute']
  diff=[int(rs['residue']['cost'])-int(rs[ref]['cost']) for _,rs in g]
  delta=sum(diff);nwin=sum(x<0 for x in diff);nlost=sum(x>0 for x in diff)
  best=min(0,min(diff)); worst=max(0,max(diff))
  pct_worst=max(x/int(rs[ref]['cost']) for x,(_,rs) in zip(diff,g))
  before={f'{k[0]}.{k[1]}':d for d,(k,_) in zip(diff,g) if d}
  summary['vs-'+ref]={'neg_is_better':delta,'pct':100*delta/a0,'wins':nwin,'ties':len(g)-nwin-nlost,'losses':nlost,
    'remove_best':delta-best,'largest_win':best,'worst_worsening':worst,
    'max_regression_pct':100*max(0,pct_worst),'case_deltas':before}
  if name=='all':
   checks[ref+'-overall-half-pct']=(a0-a1)*200>a0
   checks[ref+'-at-least-8-wins']=nwin>=8
   checks[ref+'-overall-minus-best']=delta-best<0
   checks[ref+'-no-one-case-worse-than-3pct']=all(100*int(rs['residue']['cost'])<=103*int(rs[ref]['cost']) for _,rs in g)
  elif name=='natural':
   checks[ref+'-natural-at-least-0.3pct']=(a0-a1)*1000>=3*a0
   checks[ref+'-natural-minus-best']=delta-best<0
  else:
   checks[ref+'-'+name+'-not-worse-than-0.2pct']=500*a1<=501*a0
 report[name]=summary
checks['wall-cap-2.55']=all(float(row['wall'])<=2.55 for row in rows)
print(json.dumps({'gate':all(checks.values()),'checks':checks,'slices':report},indent=2))
