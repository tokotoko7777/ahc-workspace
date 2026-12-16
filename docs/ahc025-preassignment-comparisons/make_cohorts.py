#!/usr/bin/env python3
import argparse,hashlib,json,subprocess,tempfile
from pathlib import Path
p=argparse.ArgumentParser()
for x in ('generator','excluded','output'):p.add_argument(x,type=Path)
p.add_argument('group',choices=['smoke','focus0','focus1','focus2','natural0','natural1','natural2','high'])
p.add_argument('--size',type=int)
o=p.parse_args(); used=set(map(int,o.excluded.read_text().split()))
for f in o.output.glob('*/manifest.json'):used.update(r['seed'] for r in json.loads(f.read_text()))
out=o.output/o.group
out.mkdir(parents=True,exist_ok=False); (out/'in').mkdir()
rows=[]
with tempfile.TemporaryDirectory() as dir:
 root=Path(dir); tape=root/'seeds'; inp=root/'in'
 def run(shape,num):
  ss=[]
  for j in range(num):
   text='AHC025 preassignment threshold-placement independent-dev v1 '+o.group+' '+str(shape)+' sample '+str(j)
   s=int(hashlib.sha256(text.encode()).hexdigest()[:16],16)
   assert s not in used;used.add(s);ss.append(s)
  tape.write_text(''.join(f'{s}\n' for s in ss))
  opts=sum(([f'--{k}',str(v)] for k,v in zip('NDQ',shape)),[])
  subprocess.run([o.generator.resolve(),tape,'--dir',inp,*opts],check=True,capture_output=True)
  for j,s in enumerate(ss):
   src=(inp/f'{j:04d}.txt').read_bytes(); n,d,q=map(int,src.splitlines()[0].split())
   if not shape and q>=10*n:continue
   if not shape and len(rows)>=o.size:break
   name=f'{len(rows):04d}';(out/'in'/f'{name}.txt').write_bytes(src)
   rows.append(dict(file=name,seed=s,N=n,D=d,Q=q,band='low' if q<3*n else 'mid' if q<10*n else 'high',input_sha256=hashlib.sha256(src).hexdigest()))
 shape={
   'smoke':[(30,2,60),(41,3,122),(61,5,244),(100,7,914),(36,8,137),(98,18,377),(100,25,201),(60,4,620)],
   'focus0':[(n,d,k*n+n//7) for n in (36,67,95) for d in (2,3,6,8 if n<40 else 12) for k in (2,4,7)],
   'focus1':[(n,d,k*n+n//11) for n in (43,79,100) for d in (2,4,7,10) for k in (2,3,9)],
   'focus2':[(n,d,k*n+n//9) for n in (40,66,99) for d in (2,3,5,10) for k in (2,4,8)],
   'high':[(n,d,k*n) for n,d in ((30,2),(41,5),(63,9),(100,25)) for k in (10,15,27)],
 }
 if o.group in shape:
  for cfg in shape[o.group]:run(cfg,o.size or 1)
 else:
  assert o.size;run((),max(500,4*o.size));assert len(rows)==o.size
assert len({r['input_sha256'] for r in rows})==len(rows)
(out/'manifest.json').write_text(json.dumps(rows,indent=2)+'\n')
print(o.group,len(rows))
