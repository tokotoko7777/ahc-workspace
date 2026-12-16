#!/usr/bin/env python3
"""Each solve measured on its own assigned logical CPU; hashes and full outputs retained."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import argparse,csv,hashlib,itertools,json,os,queue,subprocess,time
P=argparse.ArgumentParser()
for k in ('solver','input','out'): P.add_argument(k,type=lambda s:Path(s).resolve())
P.add_argument('--cpu',default='')
P.add_argument('--start',type=int,default=0)
P.add_argument('--stop',type=int,default=1<<30)
P.add_argument('--step',type=int,default=1)
a=P.parse_args()
workers=[int(i) for i in a.cpu.split(',') if i]
if not workers:workers=[min(os.sched_getaffinity(0))]
root=a.out;root.mkdir(parents=True,exist_ok=True)
binding=hashlib.sha256(a.solver.read_bytes()).hexdigest()
identity=root/'binary.txt'
if identity.exists():assert identity.read_text().strip()==binding
else:identity.write_text(binding+'\n')
fs=sorted(a.input.glob('[0-9][0-9][0-9][0-9].txt'))[a.start:a.stop:a.step]
ready=queue.Queue()
for c in workers:ready.put(c)
def run(f):
 name=f.stem
 sol=root/(name+'.out')
 metrics=root/(name+'.json')
 if metrics.exists():
  info=json.loads(metrics.read_text())
  assert info['input_sha']==hashlib.sha256(f.read_bytes()).hexdigest()
  assert info['output_sha']==hashlib.sha256(sol.read_bytes()).hexdigest()
  return
 c=ready.get()
 try:
  raw=f.read_bytes()
  clock=time.monotonic()
  z=subprocess.run(['taskset','-c',str(c),a.solver],input=raw,check=True,capture_output=True,timeout=8)
  dt=time.monotonic()-clock
  assert dt<6,(f,dt,c)
  sol.write_bytes(z.stdout)
  info=dict(case=name,wall_s=round(dt,8),input_sha=hashlib.sha256(raw).hexdigest(),output_sha=hashlib.sha256(z.stdout).hexdigest(),diag=z.stderr.decode().strip())
  tmp=metrics.with_suffix('.part');tmp.write_text(json.dumps(info)+'\n');tmp.replace(metrics)
 finally:ready.put(c)
with ThreadPoolExecutor(max_workers=len(workers)) as pool:
 for j,_ in enumerate(pool.map(run,fs),1):
  if j%50==0:print(j,'/',len(fs),flush=True)
