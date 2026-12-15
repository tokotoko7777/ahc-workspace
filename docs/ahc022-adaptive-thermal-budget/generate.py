#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('gen',type=Path);p.add_argument('original_seeds',type=Path);p.add_argument('out',type=Path)
p.add_argument('split',choices=['dev','pilot','test-a','test-b','stress']);a=p.parse_args()
b=a.out.resolve();b.mkdir(parents=True,exist_ok=True)
real={int(s) for s in a.original_seeds.read_text().splitlines()}
shape={
 'dev':[(0,0,s*s) for s in (1,2,3,5,6,8,10,12,14,16,18,21,24,26,28,30,29,23,19,13)]+[(10,100,s*s) for s in (15,24,30)],
 'pilot':[(0,0,s*s) for s in (3,4,7,11,15,17,19,23,27,30,22,25,29,28,20,18,16,10)],
 'test-a':[(0,0,s*s) for s in range(1,31)]*2,
 'test-b':[(0,0,s*s) for s in range(1,31)],
 'stress':[(10,100,s*s) for s in (16,20,23,25,28,30)]*2+[(50,100,s*s) for s in (20,26,30)]}
rows=[]
for i,(l,n,s) in enumerate(shape[a.split]):
 label=f'ahc022-component-revisit-ultra-v1/{a.split}/{i}'
 seed=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],'big')
 assert seed not in real
 rows.append((seed,l,n,s))
assert len(rows)==len({v[0] for v in rows})
f=b/'seeds';f.write_text(''.join(f'{v} {l} {n} {s}\n' for v,l,n,s in rows))
subprocess.run([a.gen.resolve(),f],cwd=b,check=True)
with (b/'meta.csv').open('w') as f:
 w=csv.writer(f,lineterminator='\n');w.writerow(('file','seed','L','N','S','input_sha256'))
 for i,(v,l,n,s) in enumerate(rows):
  key=f'{i:04d}';blob=(b/'in'/f'{key}.txt').read_bytes()
  x,y,z=map(int,blob.splitlines()[0].split())
  assert l in (0,x) and n in (0,y) and z==s
  w.writerow((key,v,x,y,z,hashlib.sha256(blob).hexdigest()))
