#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,hashlib,subprocess,time,resource,re
from bench import replay
p=argparse.ArgumentParser()
for k in ['vis','cohort','output']:p.add_argument(k,type=Path)
p.add_argument('arms',nargs='+')
p.add_argument('--cpu',type=int,default=3)
p.add_argument('--relax-shortest',action='store_true')
p.add_argument('--resume',action='store_true')
a=p.parse_args()
a.output.mkdir(parents=True,exist_ok=a.resume)
raw=a.output/'raw';raw.mkdir(exist_ok=a.resume);vis=a.vis.resolve()
csvfile=a.output/'scores.csv'
prior=list(csv.DictReader(csvfile.open())) if a.resume and csvfile.exists() else []
if prior:assert all(None not in x and all(v is not None for v in x.values()) for x in prior)
done=iter(prior);existing=next(done,None)
arms=[(x.split('=',1)[0],Path(x.split('=',1)[1]).resolve())for x in a.arms]
pre=['taskset','-c',str(a.cpu)]
def hs(x):return hashlib.sha256(x).hexdigest()
with csvfile.open('a' if prior else 'w')as out:
 w=csv.DictWriter(out,list(prior[0]),lineterminator='\n') if prior else None
 for k,r in enumerate(csv.DictReader((a.cohort/'manifest.csv').open())):
    ix=r['file'];inp=(a.cohort/'in'/f'{ix}.txt').resolve();data=inp.read_bytes()
    assert hs(data)==r['input_sha256']
    rotate=k%len(arms);arr=arms[rotate:]+arms[:rotate]
    if k//len(arms)%2:arr.reverse()
    for label,exe in arr:
        if existing is not None:
            assert all(existing[k]==r[k] for k in ('file','seed','input_sha256','X')) and existing['arm']==label
            old=(raw/f'{ix}.{label}.out').read_bytes()
            assert hs(old)==existing['output_sha256']
            assert replay(data,old)==tuple(int(existing[k]) for k in ('score','C','Q','M','steps','trace'))
            assert float(existing['seconds'])<2.
            existing=next(done,None);continue
        t=time.perf_counter();c0=resource.getrusage(resource.RUSAGE_CHILDREN)
        proc=subprocess.run(pre+[exe],input=data,capture_output=True,timeout=2.3)
        wall=time.perf_counter()-t;c1=resource.getrusage(resource.RUSAGE_CHILDREN)
        cpu=(c1.ru_utime-c0.ru_utime)+(c1.ru_stime-c0.ru_stime)
        assert proc.returncode==0 and wall<2.,(inp,exe,wall,proc.stderr)
        score,C,Q,m,steps,tr=replay(data,proc.stdout)
        moves=replay(data,proc.stdout,True)
        move_hash=hs('\n'.join(','.join(map(str,v))for v in moves).encode())
        assert a.relax_shortest or steps==int(r['X'])
        dest=(raw/f'{ix}.{label}.out').resolve();dest.write_bytes(proc.stdout)
        p0=subprocess.run(pre+[vis,inp,dest],capture_output=True,check=True,cwd=raw,timeout=8)
        assert p0.stdout.strip()==f'Score = {score}'.encode(),p0.stdout
        diag=' '.join(proc.stderr.decode().splitlines())
        row=dict(r,arm=label,score=score,C=C,Q=Q,M=m,steps=steps,trace=tr,
                 move_sha256=move_hash,output_sha256=hs(proc.stdout),seconds=f'{wall:.9f}',cpu=f'{cpu:.9f}',diag=diag)
        if w is None:w=csv.DictWriter(out,list(row),lineterminator='\n');w.writeheader()
        w.writerow(row);out.flush()
    if (k+1)%5==0:print(a.cohort.name,k+1,flush=True)
 assert existing is None
 print(a.cohort.name,k+1,flush=True)
