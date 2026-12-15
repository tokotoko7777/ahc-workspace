#!/usr/bin/env python3
import argparse,csv,json,random,statistics
from pathlib import Path
a=argparse.ArgumentParser()
a.add_argument('directory',type=Path);a.add_argument('out',type=Path);r=a.parse_args()
def solve(g):
 entries={}
 for row in g:entries.setdefault(row["case"],{})[row["arm"]]=row
 o={}
 ref="control" if "control" in next(iter(entries.values())) else "immediate"
 for k in next(iter(entries.values())):
  cost=[int(x[k]['cost']) for x in entries.values()]
  d=[int(x[ref]['cost'])-int(x[k]['cost']) for x in entries.values()]
  x=[x[k] for x in entries.values()]
  o[k]=dict(score=sum(cost),wtl=[sum(x>0 for x in d),d.count(0),sum(x<0 for x in d)],
     exp=sum(int(k['expanded']) for k in x),reg_after_pickup=sum(int(k['pickup_before_reg'])>0 for k in x),
     reg_after_movement=sum(int(k['pickup_before_reg'])==0 and int(k['first_reg_key'])>0 for k in x),
     graphs=sum(int(k['graphs'] or 0) for k in x),minimum_pair_saving=min(d),maximum_pair_saving=max(d),
     max_ms=max(float(k['elapsed_ms']) for k in x),med_ms=statistics.median(float(k['elapsed_ms']) for k in x))
 return o
def rd(name):return list(csv.DictReader((r.directory/(name+'.csv')).open()))
data={k:rd(k) for k in ('dev','pilot','finaldev','third','held','extra')}
names={'dev':28,'pilot':30,'finaldev':26,'third':19,'held':48,'extra':32}
assert all(len({q['seed'] for q in x})==names[k] for k,x in data.items())
assert sum(names.values())==len({x['seed'] for y in data.values() for x in y})
s={k:solve(x) for k,x in data.items()}
h,e=[{f"{a}:{x['seed']}":x for x in data[a] if x['arm']=='control'} for a in ('held','extra')]
def per(k):
 d={}
 for a,x in enumerate(data[k]):
  d.setdefault(x['seed'],{})[x['arm']]=int(x['cost'])
 return [(v['control'],v['candidate']) for v in d.values()]
samples=[per('held'),per('extra')]
randomizer=random.Random(66599901);ci=[]
for i in range(25000):
 q=[v[randomizer.randrange(len(v))] for v in samples for _ in v]
 before=sum(x for x,y in q);after=sum(y for x,y in q)
 ci.append(100*(before-after)/before)
ci.sort()
s['bootstrap95']=[ci[int(.025*len(ci))],ci[int(.975*len(ci))]]
s['combined']=solve([{**x,"case":k+':'+x['case']} for k in ('held','extra') for x in data[k]])
r.out.write_text(json.dumps(s,indent=2)+'\n')

