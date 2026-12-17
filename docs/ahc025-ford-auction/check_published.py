"""Read-only verification of the split CSV and frozen development/holdout records."""
import json,csv,hashlib,math,io
from pathlib import Path
from evidence import summary,eligible
from judge import extras,stratify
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
 met=(extras if 'distinct_ratio'in z else summary)(list(zip(a,b)))
 for k,v in met.items():
  if isinstance(v,float):assert math.isclose(v,z[k],rel_tol=1e-10,abs_tol=1e-10),(k,v,z[k])
  else:assert v==z[k],(k,v,z[k])
count=0
for t in Path('FILES.sha256').read_text().splitlines():
 h,f=t.split('  ',1);assert sha(Path(f).read_bytes())==h;count+=1
m=load('FREEZE.json')
for f,h in m['files'].items():
 if not f.startswith(('build/','tools/')):assert sha(raw(f))==h,f
ex=set(raw('exclusions.txt').decode().split());assert len(ex)==39091
assert m['source_sha256']==sha(raw('solver.cpp'))
files=[f for f in m['files']if f.startswith(('dev-ledger/','results/joined-'))]
devrows=sum(len(rows(f))for f in files)
assert devrows==m['dev_dialogues']==2424
seen=set();hashes=set();arms=m['arms']
for name,n in [('A',60),('B',96)]:
 inputs=rows('source/'+name+'.csv');assert len(inputs)==n
 dev=[x for f in files if f.endswith('-'+name+'.csv')and f.startswith('dev-ledger/')for x in rows(f)]
 joined=rows('results/joined-'+name+'.csv')
 def arm(ledger,k):
  seq=[x for x in ledger if x['arm']==k]
  assert len(seq)==n and all(all(r[t]==v for t,v in x.items())for r,x in zip(seq,inputs))
  return seq
 for k in inputs:
  assert eligible(k) and k['seed']in ex and k['seed']not in seen and k['input_sha256']not in hashes
  seen.add(k['seed']);hashes.add(k['input_sha256'])
 for a in m['diagnostic'][name]:pair(arm(dev,'base'),arm(dev,a),m['diagnostic'][name][a])
 for a in arms[:-1]:pair(arm(dev if a=='base'else joined,a),arm(joined,'solver'),m['dev'][name][a])
 for x,y in [('auction','solver'),('release','extension'),('wide','strong')]:
  assert all(i['output_sha']==j['output_sha']for i,j in zip(arm(dev,x),arm(joined,y),strict=True))
  assert m['static_agreement'][name][y]['same']==n
print('digests',count,'development',devrows,'distinct high multi',len(seen))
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
  if not eligible(x):guard[a].append(x)
  else:
   target[a].append(x)
   if tag.startswith('hold'):agg[a].append(x)
 for a in arms[:-1]:
  if target[a]:pair(target[a],target['solver'],g['panels'][a][tag])
for a in arms[:-1]:
 pair(agg[a],agg['solver'],g['aggregate'][a]);pair(guard[a],guard['solver'],g['protected'][a])
 for band,z in stratify(list(zip(agg[a],agg['solver']))).items():
  for t,v in z.items():
   u=g['bands'][a][band][t]
   if isinstance(v,float):assert math.isclose(v,u,rel_tol=1e-10,abs_tol=1e-10)
   else:assert v==u
assert total==1460 and len(agg['solver'])+len(guard['solver'])+m['panels']['stress']==292
assert g['eligible']==all(g['checks'].values())
print('hold',total,'active',len(agg['solver']),'protected',len(guard['solver']),'passed',g['eligible'])
if Path('manual/order-held.json').is_file():
 import subprocess,sys
 subprocess.run([sys.executable,'-B','manual/order_audit.py','--ledger-only'],check=True)
if Path('manual/move-replay.json').is_file():
 z=load('manual/move-replay.json');r=rows('manual/move-replay.csv')
 assert z['solver']==m['source_sha256']and len(r)==z['cases']==156
 assert all(sum(int(t[k])for t in r)==z[k]for k in ['identical','commits','single','more_than_two','energy_drop'])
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
outside=sum(not eligible(r) and r['candidate_output_sha256']!=r['incumbent_output_sha256']for r in rr)
assert bool(outside)==(not q['passed_protected'])
print('authentic',len(rr),'outside changes',outside)

