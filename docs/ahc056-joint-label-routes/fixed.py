#!/usr/bin/env python3
import argparse,csv,hashlib,resource,subprocess,time,re
from pathlib import Path
from bench import replay
p=argparse.ArgumentParser()
for k in ('vis','cohort','capture','exe','out'):p.add_argument(k,type=Path)
p.add_argument('--cpu',type=int,default=3);p.add_argument('--calls',type=int,default=12)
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
    modes=list(enumerate(('route','shadow','single','simul','pressure','joint','detail')))
    modes=modes[i%7:]+modes[:i%7]
    if i//7%2:modes.reverse()
    results={};diagnostics={}
    for mode,label in modes:
       c0=resource.getrusage(resource.RUSAGE_CHILDREN);t=time.perf_counter()
       proc=subprocess.run(pre+[exe,old,str(mode),str(a.calls)],input=data,capture_output=True,check=True,timeout=12)
       sec=time.perf_counter()-t;c1=resource.getrusage(resource.RUSAGE_CHILDREN)
       cpu=c1.ru_utime-c0.ru_utime+c1.ru_stime-c0.ru_stime
       score,C,Q,M,n,trace=replay(data,proc.stdout);assert n==int(x['X'])
       path=replay(data,proc.stdout,True);move=sha('\n'.join(','.join(map(str,v))for v in path).encode())
       save=(raw/f'{ix}.{label}.out').resolve();save.write_bytes(proc.stdout)
       off=subprocess.run(pre+[vis,infile,save],capture_output=True,check=True,cwd=raw,timeout=8)
       assert off.stdout.strip()==f'Score = {score}'.encode()
       stderr=proc.stderr.decode().splitlines()
       if label=='detail':(a.out/f'pair-{ix}.txt').write_text('\n'.join(z for z in stderr if z.startswith('PAIR '))+'\n')
       d=dict(x,arm=label,score=score,C=C,Q=Q,M=M,steps=n,trace=trace,
              move_sha256=move,output_sha256=sha(proc.stdout),seconds=f'{sec:.9f}',cpu=f'{cpu:.9f}',
              diag=' '.join(z for z in stderr if not z.startswith('PAIR ')))
       if writer is None:writer=csv.DictWriter(fp,list(d),lineterminator='\n');writer.writeheader()
       writer.writerow(d);fp.flush()
       results[label]=proc.stdout
       diagnostics[label]=tuple(map(int,next(v for v in stderr if v.startswith('JOINT ')).split()[1:]))
    assert results['shadow']==results['route']
    assert diagnostics['shadow']==diagnostics['route'],(ix,diagnostics)
    n=diagnostics['single']
    for label in ('simul','pressure','joint'):
       assert diagnostics[label][:3]==n[:3],(ix,label,diagnostics[label][:3],n[:3])
    print(ix,flush=True)
