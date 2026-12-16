#!/usr/bin/env python3
import argparse,csv,hashlib,resource,subprocess,time,re
from pathlib import Path
from bench import replay
p=argparse.ArgumentParser()
for k in ('vis','cohort','capture','exe','out'):p.add_argument(k,type=Path)
p.add_argument('--cpu',type=int,default=3);p.add_argument('--calls',type=int,default=36)
a=p.parse_args()
vis=a.vis.resolve();exe=a.exe.resolve()
a.out.mkdir(parents=True,exist_ok=False);raw=a.out/'raw';raw.mkdir()
def sha(data):return hashlib.sha256(data).hexdigest()
pre=['taskset','-c',str(a.cpu)]
with (a.out/'scores.csv').open('w') as fp:
 writer=None
 for i,x in enumerate(csv.DictReader((a.cohort/'manifest.csv').open())):
    ix=x['file'];infile=(a.cohort/'in'/f'{ix}.txt').resolve();data=infile.read_bytes()
    assert sha(data)==x['input_sha256'];old=(a.capture/'raw'/f'{ix}.base.out').resolve()
    modes=list(enumerate(('resume','prune','capacity','check')))
    modes=modes[i%4:]+modes[:i%4]
    if i//4%2:modes.reverse()
    results={};diagnostics={}
    for mode,label in modes:
       c0=resource.getrusage(resource.RUSAGE_CHILDREN);t=time.perf_counter()
       proc=subprocess.run(pre+[exe,old,str(mode),str(a.calls)],input=data,capture_output=True,check=True,timeout=12)
       sec=time.perf_counter()-t;c1=resource.getrusage(resource.RUSAGE_CHILDREN)
       cpu=c1.ru_utime-c0.ru_utime+c1.ru_stime-c0.ru_stime
       score,C,Q,M,n,trace=replay(data,proc.stdout);assert n==int(x['X'])
       path=replay(data,proc.stdout,True);move=sha('\n'.join(','.join(map(str,v))for v in path).encode())
       save=(raw/f'{ix}.{label}.out').resolve();save.write_bytes(proc.stdout)
       off=subprocess.run(pre+[vis,infile,save],capture_output=True,check=True,cwd=raw,timeout=9)
       assert off.stdout.strip()==f'Score = {score}'.encode()
       stderr=proc.stderr.decode().splitlines()
       d=dict(x,arm=label,score=score,C=C,Q=Q,M=M,steps=n,trace=trace,
              move_sha256=move,output_sha256=sha(proc.stdout),seconds=f'{sec:.9f}',cpu=f'{cpu:.9f}',diag=' '.join(stderr))
       if writer is None:writer=csv.DictWriter(fp,list(d),lineterminator='\n');writer.writeheader()
       writer.writerow(d);fp.flush()
       results[label]=proc.stdout
       diagnostics[label]=tuple(map(int,next(v for v in stderr if v.startswith('FIXAD ')).split()[1:]))
    assert results['resume']==results['prune']
    assert diagnostics['resume'][2:8]==diagnostics['prune'][2:8],(ix,diagnostics)
    print(ix,flush=True)
