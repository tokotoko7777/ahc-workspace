#!/usr/bin/env python3
from bench import replay,sha
from pathlib import Path
import argparse,csv,json,resource,re,subprocess,time
p=argparse.ArgumentParser()
for n in ('tester','cohort','results'):p.add_argument(n,type=Path)
p.add_argument('arms',nargs='+');p.add_argument('--cpu',type=int,default=3)
p.add_argument('--raw',type=Path);p.add_argument('--resume',action='store_true')
p.add_argument('--repeat',type=int,default=1)
a=p.parse_args()
arms=[(x.split('=',1)[0],Path(x.split('=',1)[1]).resolve())for x in a.arms]
m=json.loads((a.cohort/'manifest.json').read_text())
rs=[]
if a.resume and a.results.is_file():
 rs=list(csv.DictReader(a.results.open()))
len_step=len(arms)*a.repeat
prefix=len(rs)//len_step
if a.raw:a.raw.mkdir(parents=True,exist_ok=True)
patterns={'official':r'Score = (\d+)','initial':r'(?m)^#initial ([\d ]+)$','cert':r'(?m)^CERT ([\d ]+)$','joint':r'(?m)^JOINT ([^\n]+)$','orient':r'(?m)^J25OR ([^\n]+)$'}
if prefix:
 assert prefix<=len(m)
 for i in range(prefix):
  assert {x['file'] for x in rs[i*len_step:(i+1)*len_step]}=={m[i]['file']}
  assert {x['input_sha256'] for x in rs[i*len_step:(i+1)*len_step]}=={m[i]['input_sha256']}
 rs=rs[:prefix*len_step]
with a.results.open('w') as f:
 w=csv.DictWriter(f,fieldnames=list(m[0])+['arm','rep','seconds','cpu','absolute','initial','sq','stdout_sha','normal_sha','log'],lineterminator='\n')
 w.writeheader();w.writerows(rs)
 for i,z in enumerate(m[prefix:],prefix):
  src=(a.cohort/'in'/f"{z['file']}.txt").read_bytes()
  assert sha(src)==z['input_sha256']
  for rep in range(a.repeat):
   t=(i+rep)%len(arms); order=arms[t:]+arms[:t]
   if ((i+rep)//len(arms))%2:order=order[::-1]
   for name,b in order:
    c0=resource.getrusage(resource.RUSAGE_CHILDREN);s=time.perf_counter()
    x=subprocess.run(['taskset','-c',str(a.cpu),a.tester.resolve(),b],input=src,capture_output=True,timeout=2.5,check=True)
    dt=time.perf_counter()-s;c1=resource.getrusage(resource.RUSAGE_CHILDREN)
    assert dt<2.,(dt,z,name)
    cpu=(c1.ru_utime-c0.ru_utime)+(c1.ru_stime-c0.ru_stime)
    out=x.stdout.decode();err=x.stderr.decode()
    scored=replay(src,x.stdout)
    q=re.search(patterns['official'],err)
    assert q and int(q[1])==scored['absolute'],(z,name,err,scored)
    init=re.search(patterns['initial'],out)
    if init:
     from bench import fields,loads,exact_score
     ini=exact_score(loads(list(map(int,init[1].split())),fields(src)[3],int(z['D'])))
    else:ini=0
    normal=b'\n'.join(l for l in x.stdout.splitlines() if not l.startswith(b'#'))+b'\n'
    w.writerow(dict(z,arm=name,rep=rep,seconds=f'{dt:.8f}',cpu=f'{cpu:.8f}',absolute=scored['absolute'],
       initial=ini,sq=scored['final_squared'],stdout_sha=sha(x.stdout),normal_sha=sha(normal),log=';'.join(err.splitlines())))
    if a.raw:(a.raw/f"{z['file']}.{name}.{rep}.out").write_bytes(normal)
  f.flush()
  if i%5==4 or i==len(m)-1:print(a.cohort.name,i+1,len(m),flush=True)
