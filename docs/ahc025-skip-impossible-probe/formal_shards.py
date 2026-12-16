#!/usr/bin/env python3
"""Resumable, frozen original-case replay. Each 250-case shard is self-contained and hashed."""
import argparse,csv,hashlib,json,re,os,multiprocessing
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from bench import official,replay
p=argparse.ArgumentParser()
for k in ('tool','inputs','meta','incumbent','candidate','freeze','out'):p.add_argument(k,type=Path)
p.add_argument('--jobs',type=int,default=7)
p.add_argument('--cores',type=int,nargs='+')
a=p.parse_args()
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
tool=a.tool.resolve();in_dir=a.inputs.resolve();out=a.out.resolve()
programs={k:getattr(a,k).resolve() for k in ('incumbent','candidate')}
freeze=json.loads(a.freeze.read_text())
assert freeze['tag']=='low-mid-q-frozen' and freeze['original_input_manifest']==sha(a.meta)
for k,p0 in programs.items():
 assert freeze[k]['binary_sha256']==sha(p0),(k,p0)
records=list(csv.DictReader(a.meta.open()))
assert len(records)==5000 and len(set(x['seed'] for x in records))==5000
assert [r['file'] for r in records]==[f'{i:04d}' for i in range(5000)]
out.mkdir(parents=True,exist_ok=True)
proof_sha=sha(a.freeze)
ledger=out/'manifest.json'
if ledger.exists():
 assert json.loads(ledger.read_text())['freeze_sha256']==proof_sha
else:ledger.write_text(json.dumps(dict(freeze_sha256=proof_sha,total=5000,chunk=250),indent=2)+'\n')
def job(j):
 i,S=j
 tmp=out/f'full-{i:04d}.csv.tmp'
 final=out/f'full-{i:04d}.csv'
 tag=out/f'full-{i:04d}.json'
 if final.exists() and tag.exists():
  old=json.loads(tag.read_text())
  assert old['sha256']==sha(final) and old['freeze']==proof_sha
  known=list(csv.DictReader(final.open()))
  assert len(known)==2*len(S) and set(r['file'] for r in known)==set(r['file'] for r in S)
  return i,len(known),0
 names=list(programs);fields=list(S[0])+['arm','score','seconds','output_sha256']
 peak=0.
 with tmp.open('w') as f:
  w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');w.writeheader()
  for j,x in enumerate(S,i):
   p0=in_dir/(x['file']+'.txt')
   data=p0.read_bytes()
   assert sha(p0)==x['input_sha256']
   assert list(map(int,data.splitlines()[0].split()))==[int(x[m]) for m in ('N','D','Q')]
   res={}
   for k in names if j%2==0 else names[::-1]:
    y,err,t=official(tool,programs[k],data)
    m=re.fullmatch(rb'Score = (\d+)\s*',err)
    yscore=replay(data,y)['absolute']
    assert m and int(m[1])==yscore
    hx=hashlib.sha256(y).hexdigest()
    if k=='incumbent' and 'previous_dialogue_sha256' in x:
     assert hx==x['previous_dialogue_sha256'],(x['file'],k,hx,x['previous_dialogue_sha256'],t,yscore)
    res[k]=hx
    peak=max(peak,t)
    w.writerow(dict(x,arm=k,score=yscore,seconds=f'{t:.7f}',output_sha256=hx))
   n,d,q=(int(x[k]) for k in ('N','D','Q'))
  scope=freeze['scope']
  change=q<10*n and (scope=='all-low-mid' or scope=='mid-D2-D7' and q>=3*n and d<=7 or
      scope=='low-mid-D2-D7' and d<=7 or scope=='mid-D3-D7' and q>=3*n and 3<=d<=7)
  if not change:
   assert res['incumbent']==res['candidate'],(x['file'],'protected-outside-scope dialogue drift',res)
 if final.exists():final.unlink()
 tmp.rename(final)
 tag.write_text(json.dumps(dict(freeze=proof_sha,first=i,count=len(S),sha256=sha(final),max_seconds=peak),indent=2)+'\n')
 return i,2*len(S),peak
ids=list(range(0,len(records),250))
def bind():
 if a.cores:
  assert len(set(a.cores))>=a.jobs
  worker=multiprocessing.current_process()._identity[-1]-1
  os.sched_setaffinity(0,{a.cores[worker%len(a.cores)]})
with ProcessPoolExecutor(max_workers=a.jobs,initializer=bind) as ex:
 complete=0
 for i,n,t in ex.map(job,[(j,records[j:j+250]) for j in ids]):
  complete+=n
  print(i,n,t,complete,flush=True)
assert complete==10000
