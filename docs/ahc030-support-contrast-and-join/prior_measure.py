#!/usr/bin/env python3
import argparse,csv,hashlib,re,subprocess
from pathlib import Path
from time import perf_counter
from benchmark import replay,independent_live
p=argparse.ArgumentParser()
for n in ('tools','inputs','meta','out'):p.add_argument(n,type=Path)
p.add_argument('arms',nargs='+')
p.add_argument('--start',type=int,default=0);p.add_argument('--stop',type=int,default=10**9)
p.add_argument('--strict',action='store_true')
a=p.parse_args();tool=a.tools.resolve()/'target/release/tester'
b={k:Path(v).resolve() for k,v in (x.split('=',1) for x in a.arms)}
x=list(csv.DictReader(a.meta.open()))
keys='file seed N M eps total arm seconds live_seconds live_same live_solved data_sha256 score solved ops cost drills surveys guesses wrong fractional action_sha256 survey_history comments'.split()
with a.out.open('w') as f:
 w=csv.DictWriter(f,fieldnames=keys,lineterminator='\n');w.writeheader()
 for i in range(a.start,min(len(x),a.stop)):
  d=x[i];u=d['file'].removesuffix('.txt')
  data=(a.inputs/(u+'.txt')).read_bytes()
  meta={k:d[k] for k in ('N','M','eps','total')}
  assert list(map(float,data.splitlines()[0].split()))==[float(d[k]) for k in ('N','M','eps')]
  assert sum(int(row.split()[0]) for row in data.splitlines()[1:int(d['M'])+1])==int(d['total'])
  q=list(b)
  for k in q[i%len(q):]+q[:i%len(q)]:
   t=perf_counter();r=subprocess.run([tool,b[k]],input=data,capture_output=True,timeout=3.5,check=True)
   wall=perf_counter()-t
   j=replay(data,r.stdout); v=j.result()
   assert r.stderr.strip()==f'Score = {v["score"]}'.encode() and v['solved'] and wall<3
   el='';same='';solved=''
   if a.strict:
    other,live=independent_live(b[k],data)
    assert other['solved'] and other['ops']<=2*j.l and live<3,(u,k,other,live)
    same=int(other['action_sha256']==v['action_sha256'] and other['score']==v['score'])
    solved=other['solved'];el=f'{live:.6f}'
   v={k:x for k,x in v.items() if k not in ('n','m','eps')}
   w.writerow(dict(file=u,seed=d['seed'],**meta,arm=k,seconds=f'{wall:.6f}',live_seconds=el,live_same=same,live_solved=solved,
      data_sha256=hashlib.sha256(data).hexdigest(),**v,comments=' '.join(z.decode() for z in j.comments)))
   f.flush()
  if i%20==0:print(i,u,flush=True)
