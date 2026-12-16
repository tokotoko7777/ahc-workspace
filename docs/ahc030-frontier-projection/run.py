#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,hashlib,subprocess,resource,re,time
from benchmark import replay
p=argparse.ArgumentParser()
for n in ('tools','cohort','output'):p.add_argument(n,type=Path)
p.add_argument('arms',nargs='+');p.add_argument('--cpu',type=int,default=3)
p.add_argument('--repeat',type=int,default=1)
a=p.parse_args()
stable=list((x.split('=',1)[0],Path(x.split('=',1)[1]).resolve())for x in a.arms)
a.output.mkdir(parents=True,exist_ok=False)
raw=a.output/'raw';raw.mkdir()
m=list(csv.DictReader((a.cohort/'meta.csv').open()))
with (a.output/'scores.csv').open('w') as f:
 w=None
 for i,z in enumerate(m):
  dat=(a.cohort/'in'/f"{z['file']}.txt").read_bytes()
  assert hashlib.sha256(dat).hexdigest()==z['input_sha256']
  for rep in range(a.repeat):
   k=(i+rep)%len(stable);arms=stable[k:]+stable[:k]
   if (i+rep)//len(stable)%2:arms.reverse()
   for name,prog in arms:
    cpu0=resource.getrusage(resource.RUSAGE_CHILDREN)
    t=time.perf_counter()
    r=subprocess.run(['taskset','-c',str(a.cpu),a.tools.resolve()/'target/release/tester',prog],input=dat,capture_output=True,check=False,timeout=3.5)
    if r.returncode:
     (raw/f"{z['file']}.{name}.{rep}.failure.out").write_bytes(r.stdout)
     (raw/f"{z['file']}.{name}.{rep}.failure.err").write_bytes(r.stderr)
     raise RuntimeError((z,name,r.stderr.decode(errors='replace')))
    wall=time.perf_counter()-t;cpu1=resource.getrusage(resource.RUSAGE_CHILDREN)
    cpu=cpu1.ru_utime+cpu1.ru_stime-cpu0.ru_utime-cpu0.ru_stime
    j=replay(dat,r.stdout);res=j.result()
    assert r.stderr.strip()==f'Score = {res["score"]}'.encode() and res['solved'] and wall<3.,(z,name,r.stderr,wall,res)
    res={k:v for k,v in res.items() if k not in ('n','m','eps')}
    row=dict(z,arm=name,rep=rep,seconds=f'{wall:.8f}',cpu=f'{cpu:.8f}',**res,comments=' '.join(q.decode()for q in j.comments))
    if w is None:
     w=csv.DictWriter(f,fieldnames=list(row),lineterminator='\n');w.writeheader()
    w.writerow(row)
    (raw/f"{z['file']}.{name}.{rep}.out").write_bytes(r.stdout)
  f.flush()
  if (i+1)%5==0 or i+1==len(m):print(a.cohort.name,i+1,len(m),flush=True)
