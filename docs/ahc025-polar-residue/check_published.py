"""Read-only verification of the split CSV and frozen development/holdout records."""
import json,csv,hashlib,math,io
from pathlib import Path
from evidence import summary
sha=lambda b:hashlib.sha256(b).hexdigest()
def load(f):return json.loads(Path(f).read_bytes())
def raw(f):
 q=Path(f)
 if q.is_file():return q.read_bytes()
 if f=='exclusions.txt':return b''.join(p.read_bytes()for p in sorted(Path().glob('exclusions.??.txt')))
 h=None;out=[]
 for x in sorted(q.parent.glob(q.stem+'.part??.csv')):
  a,*b=x.read_bytes().splitlines(keepends=True)
  if h is None:h=a;out.append(a)
  assert h==a;out+=b
 assert h is not None,f
 return b''.join(out)
def rows(f):return list(csv.DictReader(io.StringIO(raw(f).decode())))
def pair(a,b,z):
 assert len(a)==len(b)==z['n']
 assert all(x['input_sha256']==y['input_sha256']for x,y in zip(a,b))
 met=summary(list(zip(a,b)))
 for k,v in met.items():
  if isinstance(v,float):assert math.isclose(v,z[k],rel_tol=1e-10,abs_tol=1e-10),(k,v,z[k])
  else:assert v==z[k],(k,v,z[k])
count=0
for t in Path('FILES.sha256').read_text().splitlines():
 h,f=t.split('  ',1);assert sha(Path(f).read_bytes())==h;count+=1
m=load('FREEZE.json')
for f,h in m['files'].items():
 if not f.startswith(('build/','tools/')):assert sha(raw(f))==h,f
ex=set(raw('exclusions.txt').decode().split());assert len(ex)==30435
assert m['source_sha256']==sha(raw('solver.cpp'))
devrows=sum(len(rows(f))for f in m['files']if f.startswith('dev-ledger/'))
def arm(tag,k):return [x for x in rows('dev-ledger/'+tag+'.csv')if x['arm']==k]
seen=set();hashes=set()
for name,tag in [('A','d2-dev-04'),('B','d2-B')]:
 j=arm(tag,'second');c=arm('joined-'+name,'solver');t=arm('joined-'+name,'matched')
 pair(j,c,m['dev'][name]['base']);pair(t,c,m['dev'][name]['matched'])
 for cur,other in [(c,arm(tag,'bank14')),(t,arm(tag,'joint'))]:
  assert all(r['output_sha']==x['output_sha']and r['input_sha256']==x['input_sha256']for r,x in zip(cur,other,strict=True))
 for k in j:
  assert k['seed']in ex and k['seed']not in seen and k['input_sha256']not in hashes
  seen.add(k['seed']);hashes.add(k['input_sha256'])
print('digests',count,'development',devrows,'distinct d2',len(seen))
if not Path('gate.json').is_file():raise SystemExit
g=load('gate.json')
assert g['source_sha256']==m['source_sha256']and g['freeze_sha256']==sha(raw('FREEZE.json'))
arms=m['arms'];agg={k:[]for k in arms};guard={k:[]for k in arms}
total=0
for tag,n in m['panels'].items():
 f='results/'+tag+'.csv';assert sha(raw(f))==g['results_sha256'][tag]
 inp=rows('dev/'+tag+'/manifest.csv');ledger=rows(f)
 assert len(inp)==n and len(ledger)==len(arms)*n;total+=len(ledger)
 target={k:[]for k in arms}
 for k in inp:
  assert k['seed']not in ex and k['seed']not in seen and k['input_sha256']not in hashes
  seen.add(k['seed']);hashes.add(k['input_sha256'])
 for i,x in enumerate(ledger):
  j,k=divmod(i,len(arms));a=x['arm'];assert a==arms[(j+k)%len(arms)]and int(x['order'])==k
  assert all(x[t]==v for t,v in inp[j].items())
  assert float(x['wall'])<1.85
  if int(x['D'])!=2:guard[a].append(x)
  else:
   target[a].append(x)
   if tag.startswith('hold'):agg[a].append(x)
 for a in arms[:-1]:
  if target[a]:pair(target[a],target['solver'],g['panels'][a][tag])
for a in arms[:-1]:
 pair(agg[a],agg['solver'],g['aggregate'][a]);pair(guard[a],guard['solver'],g['protected'][a])
 for band in ('low','mid','high'):
  select=lambda k:[r for r in agg[k]if r['band']==band]
  pair(select(a),select('solver'),g['bands'][a][band])
assert total==1312
assert g['eligible']==all(g['checks'].values())
print('hold',total,'active',len(agg['solver']),'protected',len(guard['solver']),'passed',g['eligible'])
if not Path('formal/paired.json').is_file():raise SystemExit
q=load('formal/paired.json');assert q['rank']==load('formal/independent.json')
assert q['source_sha256']==m['source_sha256']and g['eligible']
rr=[]
for f,h in q['tables_sha256'].items():
 assert sha(raw(f))==h;rr+=rows(f)
assert len(rr)==5000 and sum(int(r['archived_points'])for r in rr)==492832027444
assert len({r['seed']for r in rr})==len({r['input_sha256']for r in rr})==5000
assert all(r['seed']in ex and r['seed']not in seen and r['input_sha256']not in hashes for r in rr)
for k,o in q['rank'].items():
 result=0;lead=0
 for r in rr:
  b,t=int(r[k+'_better']),int(r[k+'_ties'])
  point=(10**8*(2172-2*b-t)+1086)//2172
  assert point==int(r[k+'_added']);result+=point;lead+=int(r[k+'_winner_added'])
 assert (result,lead,lead-result)==(o['own'],o['winner'],o['gap'])
outside=sum(r['D']!='2'and r['candidate_output_sha256']!=r['incumbent_output_sha256']for r in rr)
assert bool(outside)==(not q['passed_protected'])
print('authentic',len(rr),'outside changes',outside)

import subprocess,sys
subprocess.run([sys.executable,"-B","manual/split_audit.py","--ledger-only"],check=True)
