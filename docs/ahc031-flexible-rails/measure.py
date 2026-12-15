#!/usr/bin/env python3
from pathlib import Path
from tempfile import TemporaryDirectory
from benchmark import replay,sha
from time import perf_counter
import argparse,csv,re,subprocess
p=argparse.ArgumentParser()
for x in ('tools','inputs','meta','out'):p.add_argument(x,type=Path)
p.add_argument('arms',nargs='+')
p.add_argument('--start',type=int,default=0);p.add_argument('--stop',type=int,default=10**9)
a=p.parse_args();tool=(a.tools/'target/release/vis').resolve()
b={k:Path(v).resolve() for k,v in (y.split('=',1) for y in a.arms)}
m=list(csv.DictReader(a.meta.open()))
fields='file seed D N E arm score area h v d n min_slack mean_slack cols unchanged_vertical_days regimes_actual group_sha256 seconds input_sha256 output_sha256 metrics'.split()
with TemporaryDirectory() as work,a.out.open('w') as f:
 out=Path(work)/'answer.txt';wr=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');wr.writeheader()
 for i in range(a.start,min(a.stop,len(m))):
  x=m[i];u=x['file'].removesuffix('.txt');path=(a.inputs/(u+'.txt')).resolve()
  data=path.read_bytes()
  v=list(map(int,data.split()))
  d,n,e=v[1],v[2],1000000-sum(v[3:])//v[1]
  assert (d,n,e)==tuple(int(x[k]) for k in ('D','N','E'))
  order=list(b)
  for k in order[i%len(order):]+order[:i%len(order)]:
   start=perf_counter();z=subprocess.run([b[k]],input=data,capture_output=True,timeout=3.5,check=True);dt=perf_counter()-start
   val=replay(data,z.stdout)
   st=[line for line in z.stderr.decode().splitlines() if line.startswith(('RAIL ','PATCH ','PATH '))]
   if st: assert int(st[-1].split()[-1])==val['score'],(u,k,st[-1],val)
   out.write_bytes(z.stdout)
   judge=subprocess.run([tool,path,out],cwd=work,capture_output=True,check=True,timeout=8)
   assert re.search(rb'Score = (\d+)',judge.stdout+judge.stderr).group(1)==str(val['score']).encode()
   assert dt<3,(u,dt)
   wr.writerow(dict(file=u,seed=x['seed'],**{g:x[g] for g in ('D','N','E')},arm=k,**val,seconds=f'{dt:.6f}',
      input_sha256=sha(data),output_sha256=sha(z.stdout),metrics=z.stderr.decode().strip().replace('\n',' | ')))
   f.flush()
  if i%12==0:print(i,u,flush=True)
