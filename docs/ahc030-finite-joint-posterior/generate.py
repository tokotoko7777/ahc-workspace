#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess,tempfile
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('tools',type=Path);p.add_argument('seeds',type=Path);p.add_argument('out',type=Path)
p.add_argument('split',choices=['dev','pilot','held-a','held-b','stress'])
p.add_argument('--exclude',type=Path,action='append',default=[])
a=p.parse_args();t=a.tools.resolve()
w=a.out.resolve();(w/'in').mkdir(parents=True,exist_ok=True)
seed={int(x) for x in a.seeds.read_text().split()}
seed|={int(x) for x in Path(__file__).with_name('older-seeds.txt').read_text().split()}
for f in a.exclude:seed|={int(x['seed']) for x in csv.DictReader(f.open())}
fixed=[(10,2,.02),(12,2,.08),(16,2,.15),(20,2,.20),(11,3,.03),(14,3,.09),(17,3,.16),(20,3,.20)]
edge=[(20,2,.20),(20,2,.01),(20,3,.20),(20,4,.20),(10,5,.20),(20,10,.19),(20,20,.19),(15,3,.12)]
n={'dev':(30,3),'pilot':(30,3),'held-a':(80,5),'held-b':(50,3),'stress':(0,3)}[a.split]
dims=([(None,n[0])] if n[0] else [])+[(x,n[1]) for x in (edge if a.split=='stress' else fixed)]
tracked={hashlib.sha256(x.read_bytes()).hexdigest() for x in (t/'in').glob('*.txt')}
rows=[]
with tempfile.TemporaryDirectory() as z:
 z=Path(z)
 for i,(shape,c) in enumerate(dims):
  q=z/f'{i:03}';q.mkdir()
  v=[]
  for k in range(c):
   label=f'ahc030-exact-noisy-posterior-revisit/{a.split}/{i}/{k}'
   x=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],'big')
   assert x not in seed;seed.add(x);v.append(x)
  f=q/'seeds';f.write_text(''.join(f'{v}\n' for v in v))
  opt=[] if shape is None else [str(z) for x,y in zip(('--N','--M','--eps'),shape,strict=True) for z in (x,y)]
  ans=subprocess.run([t/'target/release/gen',f,'--verbose',*opt],cwd=q,check=True,capture_output=True)
  meta=list(csv.DictReader(ans.stdout.decode().splitlines()));assert len(meta)==c
  for a0,x in zip(meta,v,strict=True):
   assert a0['seed']==str(x)
   data=(q/'in'/(a0['file']+'.txt')).read_bytes();hh=hashlib.sha256(data).hexdigest()
   assert hh not in tracked;tracked.add(hh)
   u=f'{len(rows):04d}';(w/'in'/f'{u}.txt').write_bytes(data)
   a0['file']=u;rows.append(dict(a0,input_sha256=hh,stratum='system-like' if shape is None else 'fixed'))
with (w/'meta.csv').open('w') as f:
 wr=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');wr.writeheader();wr.writerows(rows)
