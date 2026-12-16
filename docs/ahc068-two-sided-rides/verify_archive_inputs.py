
"""Validate after all primary AHC068 comparisons have completed."""
from pathlib import Path
import csv,hashlib,json,sys
p=Path(sys.argv[1])
load=lambda n:json.loads((p/(n+'.manifest.json')).read_text())
phases={k:load(k) for k in ('dev','iter','repeat','depth','mutual','rendezvous','refine','finaldev','fixed','holdout','stress','official100')}
seen=set()
for k,m in phases.items():
 if k=='official100':assert [v['seed'] for v in m]==list(range(100))
 for x in m:
  assert x['seed'] not in seen,(k,x)
  seen.add(x['seed'])
  assert len(x['input_sha'])==64
control={'old','speed','extra','finalist'}
req={'finalist-fixed':('fixed',{'old','finalist','counters_off'}),'holdout':('holdout',control),
  'stress':('stress',control),'public100':('official100',control-{'extra'})}
n=legal=0; maxs=0
for k,(which,arms) in req.items():
 m=phases[which];r=list(csv.DictReader((p/(k+'.csv')).open()))
 assert len(r)==len(arms)*len(m)
 records={}
 for x in r:
  t=records.setdefault(x['seed'],{});assert x['arm'] not in t
  t[x['arm']]=x
  assert 0<float(x['wall_s'])<2 and 0<int(x['turns'])<=100000 and int(x['score'])>400
 for x in m:
  t=records[str(x['seed'])];assert set(t)==arms
  assert all(q['input_sha']==x['input_sha'] for q in t.values())
  if k=='finalist-fixed':assert len({q['output_sha'] for q in t.values()})==1
  else:maxs=max(maxs,float(t['finalist']['wall_s']))
 n+=len(m);legal+=len(r)
rec=dict(s.split('=',1) for s in (p/'CANDIDATE_FREEZE.txt').read_text().splitlines() if '=' in s)
d=hashlib.sha256((p/'candidate.cpp').read_bytes()).hexdigest()
assert d==rec['sha256']
assert (p/'candidate.cpp').read_bytes()==(p/rec['source']).read_bytes()
print(f'{n} inputs, {legal} scores, all complete and internally consistent; candidate max {maxs:.8f}s; SHA-256 {d}.')
