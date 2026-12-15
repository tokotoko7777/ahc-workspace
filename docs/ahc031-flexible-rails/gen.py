#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess,tempfile
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('tools',type=Path);p.add_argument('official',type=Path);p.add_argument('out',type=Path)
p.add_argument('split',choices=['dev','pilot','held-a','held-b','stress','harddev'])
p.add_argument('--exclude',type=Path,action='append',default=[])
a=p.parse_args();t=a.tools.resolve();w=a.out.resolve();(w/'in').mkdir(parents=True,exist_ok=True)
seen=set(map(int,a.official.read_text().split()));seen|=set(map(int,Path(__file__).with_name('excluded-seeds.txt').read_text().split()))
for f in a.exclude:
 seen|={int(z['seed']) for z in csv.DictReader(f.open())}
fix=[(18,37,3200),(46,48,1600),(11,6,2500),(29,27,24000)]
edge=[(50,50,3000),(50,50,55000),(48,40,9500),(50,7,900),(7,50,1800),(36,30,290000),(6,6,520000),(50,50,160000)]
counts={'dev':(14,2),'pilot':(14,1),'held-a':(30,2),'held-b':(30,2),'stress':(0,3),'harddev':(0,2)}[a.split]
dims=([(None,counts[0])] if counts[0] else [])+[(q,counts[1]) for q in (edge if a.split in ('stress','harddev') else fix)]
hashes={hashlib.sha256(q.read_bytes()).hexdigest() for q in (t/'in').glob('*.txt')}
rows=[]
with tempfile.TemporaryDirectory() as tmp:
 tmp=Path(tmp)
 for i,(shape,n) in enumerate(dims):
  u=tmp/f'{i:03d}';u.mkdir();seed=[]
  for k in range(n):
   label=f'ahc031-flexible-rails-mixed-constrained/{a.split}/{i}/{k}'
   z=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],'big')
   assert z not in seen;seen.add(z);seed.append(z)
  f=u/'seeds';f.write_text(''.join(f'{z}\n' for z in seed))
  flags=[] if shape is None else [str(y) for x,d in zip(('--D','--N','--E'),shape,strict=True) for y in (x,d)]
  out=subprocess.run([t/'target/release/gen',f,'--verbose',*flags],cwd=u,check=True,capture_output=True)
  for z,k in zip(csv.DictReader(out.stdout.decode().splitlines()),seed,strict=True):
   assert z['seed']==str(k)
   b=(u/'in'/(z['file']+'.txt')).read_bytes();h=hashlib.sha256(b).hexdigest()
   assert h not in hashes;hashes.add(h);v=f'{len(rows):04d}';(w/'in'/f'{v}.txt').write_bytes(b)
   z['file']=v;rows.append(dict(z,hash=h,group='ordinary' if shape is None else 'shape-'+':'.join(map(str,shape))))
with (w/'meta.csv').open('w') as f:
 wr=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');wr.writeheader();wr.writerows(rows)
