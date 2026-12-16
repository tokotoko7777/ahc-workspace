import argparse,csv,hashlib,re,resource,subprocess,time
from pathlib import Path
from bench import replay
p=argparse.ArgumentParser()
for k in ('vis','cohort','capture','exe','out'):p.add_argument(k,type=Path)
p.add_argument('--cpu',type=int,default=3);p.add_argument('--calls',type=int,default=24)
a=p.parse_args()
vis=a.vis.resolve();exe=a.exe.resolve()
a.out.mkdir(parents=True,exist_ok=False);raw=a.out/'raw';raw.mkdir()
sha=lambda b:hashlib.sha256(b).hexdigest()
arms=['fixedMore','fixedShort','fixedLocal','fixedLayer','fixedSquare','fixedShadow']
with (a.out/'scores.csv').open('w')as fp:
 writer=None
 for ix,x in enumerate(csv.DictReader((a.cohort/'manifest.csv').open())):
  idx=x['file'];old=(a.capture/'raw'/f'{idx}.base.out').resolve();src=(a.cohort/'in'/f'{idx}.txt').resolve();dat=src.read_bytes()
  assert sha(dat)==x['input_sha256']
  order=list(range(len(arms)));i=ix%len(order);order=order[i:]+order[:i]
  if ix//len(order)%2:order.reverse()
  report={}
  for num in order:
   label=arms[num]
   ru=resource.getrusage(resource.RUSAGE_CHILDREN);t=time.perf_counter()
   z=subprocess.run(['taskset','-c',str(a.cpu),exe,old,str(num),str(a.calls)],input=dat,capture_output=True,check=True,timeout=15)
   wall=time.perf_counter()-t;rg=resource.getrusage(resource.RUSAGE_CHILDREN);cpu=rg.ru_utime+rg.ru_stime-ru.ru_utime-ru.ru_stime
   score,C,Q,M,n,tr=replay(dat,z.stdout)
   seq=replay(dat,z.stdout,True);move=sha('\n'.join(','.join(map(str,v))for v in seq).encode())
   if label in ('fixedMore','fixedShort','fixedShadow'):assert n==int(x['X'])
   assert int(x['X'])<=n<=int(x['T'])
   f=(raw/f'{idx}.{label}.out').resolve();f.write_bytes(z.stdout)
   o=subprocess.run(['taskset','-c',str(a.cpu),vis,src,f],capture_output=True,check=True,cwd=raw,timeout=8)
   assert o.stdout.strip()==f'Score = {score}'.encode()
   parts=z.stderr.decode().splitlines()
   row=dict(x,arm=label,score=score,C=C,Q=Q,M=M,steps=n,trace=tr,move_sha256=move,output_sha256=sha(z.stdout),
       seconds=f'{wall:.9f}',cpu=f'{cpu:.9f}',diag=' '.join(parts))
   m=re.fullmatch(r'FIXSLACK ((?:\d+ ){13}\d+)',parts[0]);assert m
   ar=tuple(map(int,m[1].split()));assert ar[4]==a.calls
   report[label]=ar
   if label=='fixedShadow':assert z.stdout==old.read_bytes()
   if writer is None:writer=csv.DictWriter(fp,list(row),lineterminator='\n');writer.writeheader()
   writer.writerow(row);fp.flush()
  assert report['fixedShadow']==report['fixedLayer']
  print(idx,flush=True)
