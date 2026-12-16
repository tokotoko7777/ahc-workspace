import argparse,csv,hashlib,subprocess,time,resource
from pathlib import Path
from bench import replay
p=argparse.ArgumentParser()
for k in ('vis','cohort','capture','exe','out'):p.add_argument(k,type=Path)
p.add_argument('--cpu',type=int,default=3);p.add_argument('--calls',type=int,default=24)
a=p.parse_args();a.out.mkdir(exist_ok=False,parents=True);raw=a.out/'raw';raw.mkdir()
sha=lambda b:hashlib.sha256(b).hexdigest()
with (a.out/'scores.csv').open('w')as f:
 writer=None
 for x in csv.DictReader((a.cohort/'manifest.csv').open()):
  ix=x['file'];old=(a.capture/'raw'/f'{ix}.base.out').resolve();inp=(a.cohort/'in'/f'{ix}.txt').resolve();dat=inp.read_bytes()
  assert sha(dat)==x['input_sha256']
  c0=resource.getrusage(resource.RUSAGE_CHILDREN);tt=time.perf_counter()
  z=subprocess.run(['taskset','-c',str(a.cpu),a.exe.resolve(),old,str(a.calls)],input=dat,capture_output=True,timeout=15,check=True)
  t=time.perf_counter()-tt;c1=resource.getrusage(resource.RUSAGE_CHILDREN);cpu=c1.ru_utime+c1.ru_stime-c0.ru_utime-c0.ru_stime
  s,c,q,m,n,tag=replay(dat,z.stdout);assert int(x['X'])<=n<=int(x['T'])
  route=replay(dat,z.stdout,True)
  move=sha('\n'.join(','.join(map(str,v))for v in route).encode())
  dest=(raw/f'{ix}.paired.out').resolve();dest.write_bytes(z.stdout)
  vs=subprocess.run(['taskset','-c',str(a.cpu),a.vis.resolve(),inp,dest],capture_output=True,check=True,cwd=raw,timeout=8)
  assert vs.stdout.strip()==f'Score = {s}'.encode()
  log=z.stderr.decode().splitlines();(a.out/f'pair-{ix}.txt').write_text('\n'.join(log)+'\n')
  d=dict(x,arm='paired',score=s,C=c,Q=q,M=m,steps=n,trace=tag,move_sha256=move,output_sha256=sha(z.stdout),seconds=f'{t:.9f}',cpu=f'{cpu:.9f}',diag=log[-1])
  if writer is None:writer=csv.DictWriter(f,list(d),lineterminator='\n');writer.writeheader()
  writer.writerow(d);f.flush()
