#!/usr/bin/env python3
import argparse,csv,hashlib,json,subprocess,tempfile
from pathlib import Path
p=argparse.ArgumentParser()
for n in ('gen','original','out'):p.add_argument(n,type=Path)
p.add_argument('group',choices=('smoke','natural1','middle1','natural2','middle2','natural3','natural4','natural5','natural6','natural7','natural8','repair-focus','half-focus','union-focus','paired-focus','extreme-focus','match-focus','d2-natural','d2-focus','regime','high-smoke','held-natural','held-d2-natural','held-d2-focus','held-d2-stress','held-focus','stress','high-guard','speed-focus','speed-natural','speed-high'))
p.add_argument('--exclude',type=Path)
p.add_argument('--permit-hold',type=Path)
p.add_argument('--series',default='')
a=p.parse_args()
if a.group.startswith(('held','speed')) or a.group in ('stress','high-guard'):
 assert a.permit_hold and a.permit_hold.is_file()
 z=json.loads(a.permit_hold.read_text());assert z['frozen'] and z['library_readback']
raw=a.original.read_bytes()
assert hashlib.sha256(raw).hexdigest()=='8a39261299bef0387172c0e0c4523c49b0cb993efd4f702ec7cf5124cf5b4c55'
used=set(map(int,raw.split()));assert len(used)==5000
if a.exclude:used.update(map(int,a.exclude.read_text().split()))
for x in a.out.glob('*/manifest.json'):
 used.update(v['seed'] for v in json.loads(x.read_text()))
out=a.out/a.group
assert not out.exists(),out
(out/'in').mkdir(parents=True)
rows=[]
pool=9000 if a.group in ('d2-natural','held-d2-natural') else 800
number={'smoke':10,'natural1':72,'natural2':90,'natural3':108,'natural4':120,'natural5':108,'natural6':108,'natural7':120,'natural8':108,'speed-natural':120,'d2-natural':108,'held-d2-natural':150,'held-natural':150}
spec={'middle1':[(n,d,k*n) for n in (38,70,100) for d in (2,3,5,7) for k in (3,6,9)],
      'middle2':[(n,d,k*n+n//4) for n in (43,81) for d in (2,3,5,7) for k in (3,5,8)],
      'd2-focus':[(n,2,q) for n in (32,55,79,100) for q in (2*n,3*n-1,3*n,n*4+13,6*n,9*n)],
      'match-focus':[(n,d,k*n+n//13) for n in (49,84,98) for d in (3,6,10,12) for k in (2,4,8)],
      'extreme-focus':[(n,d,k*n+n//8) for n in (37,71,100) for d in (3,5,7) for k in (2,3,6,9)],
      'paired-focus':[(n,d,k*n+n//11) for n in (40,76,96) for d in (3,6,9,10) for k in (2,4,8)],
      'union-focus':[(n,d,k*n+n//6) for n in (46,73,98) for d in (3,5,7) for k in (2,3,6,9)],
      'half-focus':[(n,d,k*n+n//7) for n in (39,64,85,99) for d in (2,3,5,7) for k in (3,5,9)],
      'repair-focus':[(n,d,k*n+n//5) for n in (41,69,93) for d in (3,5,7) for k in (2,3,6,9)],
      'regime':[(n,d,q) for n in (35,66,97) for d in (2,5,7,12 if n>48 else 8) for q in (2*n,3*n-1,9*n)],
      'held-d2-focus':[(n,2,q) for n in (31,59,83,99) for q in (2*n,2*n+12,3*n,5*n+7,7*n,10*n-1)],
      'held-d2-stress':[(30,2,60),(30,2,89),(37,2,110),(49,2,147),(67,2,200),(77,2,231),(90,2,899),(99,2,989),(100,2,201),(100,2,999)],
      'held-focus':[(n,d,k*n+n//3) for n in (37,61,96) for d in (2,3,5,7) for k in (2,3,6,9)],
      'stress':[(30,2,60),(30,7,88),(40,3,120),(75,3,224),(98,4,295),(100,2,999),(100,25,299),(100,25,999),(100,5,999),(97,7,970-1)],
      'speed-focus':[(n,d,k*n+n//9) for n in (39,67,99) for d in (3,5,7) for k in (2,3,6,9)],
      'speed-high':[(30,2,300),(63,5,630),(60,4,703),(53,9,1595),(100,2,3200),(100,25,2997),(99,19,2801),(76,17,1902)],
      'high-smoke':[(30,2,300),(42,7,420),(66,11,660),(100,2,1127),(96,22,3150),(93,21,2518)],
      'high-guard':[(30,2,300),(60,5,600),(60,4,601),(50,9,1500),(100,2,3198),(100,25,3200),(98,21,3000),(73,16,1900)]}
rep={'middle1':2,'middle2':3,'regime':1,'repair-focus':2,'half-focus':2,'union-focus':2,'paired-focus':2,'extreme-focus':2,'match-focus':2,'d2-focus':4,'held-d2-focus':4,'held-d2-stress':4,'held-focus':2,'stress':4,'high-guard':3,'high-smoke':3,'speed-focus':2,'speed-high':3}
def seed(i):
 tag=f'ahc025-joint-start-20261216-v1/{a.group}/{i}' if not a.series else f'ahc025-joint-start-20261216-v1/{a.series}/{a.group}/{i}'
 s=int(hashlib.sha256(tag.encode()).hexdigest()[:16],16)
 assert s not in used
 used.add(s)
 return s
with tempfile.TemporaryDirectory() as tmp:
 q=Path(tmp); inp=q/'in';tape=q/'seed.txt'
 def generate(sd,shape=()):
  tape.write_text(''.join(f'{s}\n' for s in sd)); opts=[]
  if shape:opts=sum(([f'--{x}',str(y)] for x,y in zip('NDQ',shape,strict=True)),[])
  subprocess.run([a.gen.resolve(),tape,'--dir',inp,*opts],cwd=q,check=True,capture_output=True)
 def add(i,sd):
  text=(inp/f'{i:04d}.txt').read_bytes()
  n,d,q=map(int,text.splitlines()[0].split())
  key=f'{len(rows):04d}'
  (out/'in'/f'{key}.txt').write_bytes(text)
  rows.append(dict(file=key,seed=sd,N=n,D=d,Q=q,band=('low' if q<3*n else 'mid' if q<10*n else 'high'),
                   input_sha256=hashlib.sha256(text).hexdigest()))
 if a.group in number:
  sd=[seed(i) for i in range(pool)]
  generate(sd)
  for i,s in enumerate(sd):
   n,d,q=map(int,(inp/f'{i:04d}.txt').read_bytes().splitlines()[0].split())
   if a.group=='held-natural' or q<10*n and (a.group not in ('d2-natural','held-d2-natural') or d==2):add(i,s)
   if len(rows)==number[a.group]:break
 else:
  for j,shape in enumerate(spec[a.group]):
   sd=[seed(j*rep[a.group]+i)for i in range(rep[a.group])]
   generate(sd,shape)
   for i,s in enumerate(sd):add(i,s)
 assert len(rows)==number.get(a.group,len(spec.get(a.group,[]))*rep.get(a.group,0))
 assert len({x['input_sha256'] for x in rows})==len(rows)
 (out/'manifest.json').write_text(json.dumps(rows,indent=2)+'\n')
print(a.group,len(rows),{x:sum(r['band']==x for r in rows)for x in ('low','mid','high')})
