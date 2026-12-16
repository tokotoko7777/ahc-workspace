import argparse,csv,hashlib,resource,subprocess,time
from pathlib import Path
from bench import replay
p=argparse.ArgumentParser()
for k in ('vis','cohort','capture','exe','out'):p.add_argument(k,type=Path)
p.add_argument('--cpu',type=int,default=3);p.add_argument('--calls',type=int,default=24)
a=p.parse_args();a.out.mkdir(parents=True,exist_ok=False);raw=a.out/'raw';raw.mkdir()
sha=lambda s:hashlib.sha256(s).hexdigest()
labels=('fixed4','randomS','pressureS','layerS','twoS','shadowS','fixed5')
prep=['taskset','-c',str(a.cpu)]
with (a.out/'scores.csv').open('w')as f:
 writer=None
 for ik,x in enumerate(csv.DictReader((a.cohort/'manifest.csv').open())):
  key=x['file'];old=(a.capture/'raw'/f'{key}.base.out').resolve();inp=(a.cohort/'in'/f'{key}.txt').resolve();data=inp.read_bytes()
  assert sha(data)==x['input_sha256']
  orders=list(range(7));rot=ik%7;orders=orders[rot:]+orders[:rot]
  if ik//7%2:orders.reverse()
  outs={};diag={}
  for mode in orders:
   name=labels[mode];a0=resource.getrusage(resource.RUSAGE_CHILDREN);t=time.perf_counter()
   z=subprocess.run(prep+[a.exe.resolve(),old,str(mode),str(a.calls)],input=data,capture_output=True,check=True,timeout=18)
   wall=time.perf_counter()-t;a1=resource.getrusage(resource.RUSAGE_CHILDREN);cpu=a1.ru_utime+a1.ru_stime-a0.ru_utime-a0.ru_stime
   s,c,q,m,n,tr=replay(data,z.stdout);seq=replay(data,z.stdout,True)
   assert n-int(x['X'])==sum(w[2]==4 for w in seq) and n<=int(x['T'])
   if mode in (0,5,6):assert n==int(x['X'])
   if mode==5:assert z.stdout==old.read_bytes()
   movesha=sha('\n'.join(','.join(map(str,w))for w in seq).encode())
   file=(raw/f'{key}.{name}.out').resolve();file.write_bytes(z.stdout)
   o=subprocess.run(prep+[a.vis.resolve(),inp,file],capture_output=True,cwd=raw,check=True,timeout=8)
   assert o.stdout.strip()==f'Score = {s}'.encode()
   lines=z.stderr.decode().splitlines();assert lines[-1].startswith('FIXSTAY ')
   fixed=tuple(map(int,lines[-1].split()[1:]));assert fixed[4]==a.calls
   (a.out/f'{key}.{name}.txt').write_text('\n'.join(lines)+'\n')
   row=dict(x,arm=name,score=s,C=c,Q=q,M=m,steps=n,trace=tr,move_sha256=movesha,output_sha256=sha(z.stdout),
        seconds=f'{wall:.9f}',cpu=f'{cpu:.9f}',diag=lines[-1])
   if writer is None:writer=csv.DictWriter(f,list(row),lineterminator='\n');writer.writeheader()
   writer.writerow(row);f.flush()
   outs[name]=z.stdout;diag[name]=fixed
  assert outs['fixed4']==outs['fixed5'] and diag['fixed4']==diag['fixed5']
  assert diag['layerS']==diag['shadowS']
  print(key,flush=True)
