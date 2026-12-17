"""Scoring stage only. Requires a completed frozen gate. Run under a shared exclusive flock."""
from pathlib import Path
from evidence import *
from run import test,sha
from datetime import datetime,timezone
import argparse,subprocess,os,time
p=argparse.ArgumentParser()
p.add_argument('archive',type=Path,help='official public archive with seeds, inputs, ranks, scores, tools.zip')
p.add_argument('prior',type=Path,help='twenty immutable validation/original/cases-*.csv from 55b67d89')
p.add_argument('--cpu',type=int,default=8)
p.add_argument('--root',type=Path,default=Path('formal'))
a=p.parse_args();os.sched_setaffinity(0,{a.cpu})
m=json.loads(Path('FREEZE.json').read_bytes());validate(m)
g=json.loads(Path('gate.json').read_bytes())
assert g['eligible'] and g['source_sha256']==m['source_sha256'] and g['binary_sha256']==m['binary_sha256']
assert g['freeze_sha256']==sha(Path('FREEZE.json').read_bytes())
for tag,h in g['results_sha256'].items():assert sha(Path('results',tag+'.csv').read_bytes())==h
expected={'seeds':'8a39261299bef0387172c0e0c4523c49b0cb993efd4f702ec7cf5124cf5b4c55',
'inputs':'f976c335d6768704d98d48ff174bab34fff41a4ab1b72d91d74fd142a07b91ad',
'scores':'3656f77a7b2c5c59e1e1e78d39eeb5c47d89f830e24d708da2beba914ec1dbeb',
'ranks':'eb86244b1287b95a65023919a5925cdda3845f0605fd30014651feb9be08c4af',
'tools.zip':'ac864127f401f74403a464f45d4188ba65e5caa680ab42e2f14bd6824710fdfe'}
for key,h in expected.items():assert sha((a.archive/key).read_bytes())==h
def stamp(text):
 print(text,datetime.now(timezone.utc).isoformat(),os.getloadavg(),flush=True)
stamp('formal/start')
ledger={};allhash=hashlib.sha256()
for filename,h in json.loads(Path('old-ledger.json').read_bytes()).items():
 b=(a.prior/filename).read_bytes()
 assert hashlib.sha1(f"blob {len(b)}\0".encode()+b).hexdigest()==h
 allhash.update(b)
 for x in csv.DictReader(b.decode().splitlines()):
  k=x['file'];assert k not in ledger; ledger[k]=x
assert len(ledger)==5000
rows=list(csv.DictReader((a.archive/'inputs').open()))
assert len(rows)==5000 and [r['seed']for r in rows]==(a.archive/'seeds').read_text().splitlines()
a.root.mkdir(exist_ok=True);inputs=a.root/'in'
if not inputs.exists():subprocess.run(['tools/target/release/gen',a.archive/'seeds','--dir',inputs],check=True)
h=hashlib.sha256()
for i,r in enumerate(rows):
 k=r['file'];assert k==f'{i:04}'
 b=(inputs/f'{k}.txt').read_bytes();h.update(b)
 assert tuple(map(int,b.splitlines()[0].split()))==tuple(int(r[x])for x in ('N','D','Q'))
 assert sha(b)==ledger[k]['input_sha256'] and all(ledger[k][v]==w for v,w in r.items())
 r['input_sha256']=sha(b)
assert h.hexdigest()=='b62d14f9d307992485fc99877aec2444c08b4ebff4e05ecb510940fcd552037e'
ref=dict(ledger_sha256=allhash.hexdigest(),files=expected,sha256_all=h.hexdigest(),old='04700d76a901b392fb29d2d5f01a58d388975c67614b3fbceb315ca1adfaf412',
         source=m['source_sha256'],binary=m['binary_sha256'],scope=m['scope'])
tag=a.root/'verified.json'
if tag.exists():assert json.loads(tag.read_bytes())==ref
else:tag.write_text(json.dumps(ref,indent=2)+'\n')
def run(i,arm):
 r=rows[i];k=r['file']
 d=a.root/arm;d.mkdir(exist_ok=True)
 rec=d/(k+'.json');raw=d/(k+'.txt.gz')
 digest=m['files']['build/'+arm]
 if rec.exists():
  v=json.loads(rec.read_bytes())
  assert all(v[x]==z for x,z in r.items()) and v['binary_sha256']==digest
  assert sha(gzip.decompress(raw.read_bytes()))==v['output_sha256']
  return v
 b=(inputs/(k+'.txt')).read_bytes();assert sha(b)==r['input_sha256']
 z,stdout,stderr=test('tools/target/release/tester','build/'+arm,b)
 assert sha(stdout)==z['output_sha'] and float(z['wall'])<1.85
 checked=r|dict(score=z['score'],seconds=z['wall'],cpu=z['cpu'],output_sha256=z['output_sha'],binary_sha256=digest)
 raw.write_bytes(gzip.compress(stdout,compresslevel=2,mtime=0))
 tmp=rec.with_suffix('.work');tmp.write_text(json.dumps(checked,separators=(',',':'))+'\n');tmp.replace(rec)
 return checked
# Predeclared 100-case retest, old frozen vs candidate alternating. No case
# chosen by the data. Any changed outcome triggers full old rerun. A failed
# protected transcript remains an acceptance failure, not a reason to resample.
sample=[];order=[]
for j,i in enumerate(range(0,5000,50)):
 pair=['base',m['arm']]
 if j&1:pair.reverse()
 order.append(pair)
 t={x:run(i,x)for x in pair}
 new=t['base'];old=ledger[new['file']]
 sample.append(dict(file=new['file'],score_equal=int(old['candidate_score'])==new['score'],
   dialogue_equal=old['candidate_output_sha256']==new['output_sha256'],seconds_prior=float(old['candidate_seconds']),seconds_replay=new['seconds']))
changed=[r['file']for r in sample if not r['score_equal']or not r['dialogue_equal']]
report=dict(n=len(sample),changed=changed,max_elapsed=max(x['seconds_replay']for x in sample),records=sample)
(a.root/'retest.json').write_text(json.dumps(report,indent=2)+'\n')
stamp(f'representative complete: differences {len(changed)}')
outside=[]
for i,r in enumerate(rows):
 pair=[m['arm']]+(['base']if changed else [])
 if i&1:pair.reverse()
 t={x:run(i,x)for x in pair}
 new=t[m['arm']];oldhash=t['base']['output_sha256']if changed else ledger[r['file']]['candidate_output_sha256']
 if not eligible(r) and new['output_sha256']!=oldhash:outside.append(r['file'])
 if (i+1)%250==0:stamp(f'{i+1}/5000, outside={len(outside)}')
(a.root/'scope.json').write_text(json.dumps(dict(outside_changes=outside,full_old=bool(changed)),indent=2)+'\n')
stamp('formal/finished')
subprocess.run(['python3','formal_audit.py',a.archive,inputs,a.prior,a.root/m['arm'],a.root/'ranked','FREEZE.json','gate.json'],check=True)
