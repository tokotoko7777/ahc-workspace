#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,hashlib,re,resource,subprocess,time
from bench import replay
p=argparse.ArgumentParser()
for k in ('vis','exe','cohort','output'):p.add_argument(k,type=Path)
p.add_argument('--cpu',type=int,default=3)
p.add_argument('--extra',action='store_true')
a=p.parse_args()
sha=lambda x:hashlib.sha256(x).hexdigest()
a.output.mkdir(exist_ok=False,parents=True)
raw=a.output/'raw';raw.mkdir()
pre=['taskset','-c',str(a.cpu),a.exe.resolve()]
with (a.output/'scores.csv').open('w')as f:
 w=None
 for i,x in enumerate(csv.DictReader((a.cohort/'manifest.csv').open())):
    idx=x['file'];src=(a.cohort/'in'/f'{idx}.txt').resolve();dat=src.read_bytes()
    assert sha(dat)==x['input_sha256']
    order=[('fixBase',0),('fixShadow',1),('fixCommit',2)]
    if a.extra:order.extend([('fixHint',3),('fixBalanced',4)])
    n=len(order);t=i%n;order=order[t:]+order[:t]
    if (i//n)%2:order.reverse()
    checks={}
    for name,mode in order:
        a0=resource.getrusage(resource.RUSAGE_CHILDREN);t0=time.perf_counter()
        z=subprocess.run(pre+[str(mode)],input=dat,capture_output=True,check=True,timeout=9)
        sec=time.perf_counter()-t0;c1=resource.getrusage(resource.RUSAGE_CHILDREN)
        cpu=c1.ru_utime+c1.ru_stime-a0.ru_utime-a0.ru_stime
        score,c,q,m,steps,trace=replay(dat,z.stdout)
        path=replay(dat,z.stdout,True)
        move=sha('\n'.join(','.join(map(str,v))for v in path).encode())
        assert steps==int(x['X'])
        dest=(raw/f'{idx}.{name}.out').resolve();dest.write_bytes(z.stdout)
        official=subprocess.run(['taskset','-c',str(a.cpu),a.vis.resolve(),src,dest],check=True,capture_output=True,cwd=raw,timeout=8)
        assert official.stdout.strip()==f'Score = {score}'.encode()
        diag=' '.join(z.stderr.decode().splitlines())
        d=dict(x,arm=name,score=score,C=c,Q=q,M=m,steps=steps,trace=trace,move_sha256=move,output_sha256=sha(z.stdout),
               seconds=f'{sec:.9f}',cpu=f'{cpu:.9f}',diag=diag)
        if w is None:w=csv.DictWriter(f,list(d),lineterminator='\n');w.writeheader()
        w.writerow(d);f.flush()
        m=re.search(r'FW ((?:\d+ ){8})',diag)
        assert m;checks[name]=sha(z.stdout),m[1].split()
    y,u=checks['fixBase'];v,s=checks['fixShadow']
    assert y==v and u==s
    assert u[2]==checks['fixCommit'][1][2]
    print('fixed',i+1,flush=True)
