#!/usr/bin/env python3
import argparse,csv,hashlib,re,subprocess,time
from pathlib import Path
from verify import checked,KEYS
p=argparse.ArgumentParser()
for k in ('tester','replay','cases','meta','out'):p.add_argument(k,type=Path)
p.add_argument('arms',nargs='+');p.add_argument('--start',type=int,default=0);p.add_argument('--stop',type=int,default=50000)
p.add_argument('--every-python',type=int,default=7)
a=p.parse_args()
out=a.out;tester=a.tester.resolve();fast=a.replay.resolve()
arms={k:Path(v).resolve() for k,v in (t.split('=',1) for t in a.arms)}
tag=['R','ponds','tripled','forecasts','site_changes','release_changes','wide_calls','wide_pairs','wide_triples','proactive_calls','proactive_wins']
with out.open('w') as f:
 w=csv.DictWriter(f,fieldnames=KEYS+tag,lineterminator='\n');w.writeheader()
 rows=list(csv.DictReader(a.meta.open()))
 for i in range(a.start,min(a.stop,len(rows))):
  m=rows[i];q=(a.cases/(m['file']+'.txt')).resolve();x=q.read_bytes()
  line=x.splitlines()
  n,k,r=line[0].decode().split()
  assert n=='50' and k=='1000' and abs(float(r)-float(m['R']))<1e-9
  ponds=sum(v.count(b'#') for v in line[1:51])
  ds={}
  pool=list(arms);z=i%len(pool)
  for arm in pool[z:]+pool[:z]:
   t=time.monotonic()
   r0=subprocess.run([tester,arms[arm]],input=x,capture_output=True,check=True,timeout=1.97)
   wall=time.monotonic()-t
   assert wall<1.95
   r1=subprocess.run([fast,q],input=r0.stdout,capture_output=True,check=True,timeout=2)
   score,moved,accepted=map(int,r1.stdout.split())
   own=re.findall(rb'^Raw score = (\d+)$',r0.stderr,re.M)
   off=re.findall(rb'^Score = (\d+)$',r0.stderr,re.M)
   assert len(own)==len(off)==1 and score==int(off[0])==int(own[0]),(q,arm,r0.stderr[-2000:])
   if a.every_python and i%a.every_python==0:
    from benchmark import replay
    assert dict(score=score,moved=moved,accepted=accepted)==replay(x,r0.stdout)
   g={k.decode():int(v) for k,v in re.findall(rb'(\w+)=(\d+)',r0.stderr) if k.decode() in KEYS+tag and k!=b'accepted'}
   assert g.get('timeout_turns',0)==0
   w.writerow(dict(seed=m['seed'],file=m['file'],arm=arm,score=score,moved=moved,accepted=accepted,wall=f'{wall:.6f}',
      internal_diff=0,input_sha=hashlib.sha256(x).hexdigest(),protocol=hashlib.sha256(r0.stdout).hexdigest(),R=r,ponds=ponds,**g))
   f.flush();ds[arm]=score
  if i%8==0:print(i,ds,flush=True)

