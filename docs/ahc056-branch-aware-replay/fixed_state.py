#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,hashlib,subprocess,resource,time
from bench import replay
p=argparse.ArgumentParser()
for k in ['vis','fixed','cohort','parents','output']:p.add_argument(k,type=Path)
p.add_argument('--cpu',type=int,default=3)
a=p.parse_args()
a.output.mkdir(exist_ok=False,parents=True)
raw=a.output/'raw';raw.mkdir()
pre=['taskset','-c',str(a.cpu)]
def sha(x):return hashlib.sha256(x).hexdigest()
with (a.output/'scores.csv').open('w') as f:
 w=None
 for i,x in enumerate(csv.DictReader((a.cohort/'manifest.csv').open())):
    ix=x['file'];inp=(a.cohort/'in'/f'{ix}.txt').resolve();data=inp.read_bytes()
    prev=(a.parents/f'{ix}.candidate.out').resolve()
    old=replay(data,prev.read_bytes(),True)
    arms=['old','single','pair','exact','group']
    off=i%len(arms);arms=arms[off:]+arms[:off]
    if i//len(arms)%2:arms.reverse()
    for k in arms:
        start=time.perf_counter();c0=resource.getrusage(resource.RUSAGE_CHILDREN)
        r=subprocess.run(pre+[a.fixed.resolve(),k,prev],input=data,check=True,capture_output=True,timeout=15)
        wall=time.perf_counter()-start;c1=resource.getrusage(resource.RUSAGE_CHILDREN)
        cpu=(c1.ru_utime-c0.ru_utime)+(c1.ru_stime-c0.ru_stime)
        score,C,Q,m,steps,z=replay(data,r.stdout)
        assert replay(data,r.stdout,True)==old and steps==int(x['X'])
        out=(raw/f'{ix}.{k}.out').resolve();out.write_bytes(r.stdout)
        u=subprocess.run(pre+[a.vis.resolve(),inp,out],check=True,capture_output=True,cwd=raw,timeout=10)
        assert u.stdout.strip()==f'Score = {score}'.encode()
        d=dict(x,arm=k,score=score,C=C,Q=Q,M=m,steps=steps,trace=z,move_sha256=sha(str(old).encode()),
               output_sha256=sha(r.stdout),seconds=f'{wall:.9f}',cpu=f'{cpu:.9f}',diag=' '.join(r.stderr.decode().splitlines()))
        if w is None:w=csv.DictWriter(f,list(d),lineterminator='\n');w.writeheader()
        w.writerow(d);f.flush()
    print('fixed state',i+1,flush=True)
