#!/usr/bin/env python3
from pathlib import Path
from tempfile import TemporaryDirectory
import argparse,csv,hashlib,subprocess
p=argparse.ArgumentParser()
p.add_argument('tools',type=Path);p.add_argument('official',type=Path);p.add_argument('out',type=Path)
p.add_argument('label',choices=['dev','pilot','held-a','held-b','large','small','branch','major-held'])
a=p.parse_args()
t=a.tools.resolve();op=a.out.resolve();(op/'in').mkdir(parents=True,exist_ok=True)
seen=set(map(int,a.official.read_text().split()))|set(map(int,Path(__file__).with_name('prior-seeds.txt').read_text().split()))
sha=lambda b:hashlib.sha256(b).hexdigest()
known={sha(x.read_bytes()) for x in (t/'in').glob('*.txt')}
todo={'dev':(16,None),'pilot':(16,None),'held-a':(24,None),'held-b':(24,None),
      'large':(12,lambda n,m,k:n>=18 and m>=480),'small':(12,lambda n,m,k:n<=8),'branch':(20,None),'major-held':(32,None)}
count,predicate=todo[a.label];rows=[]
with TemporaryDirectory() as tmp:
 w=Path(tmp)
 for batch in range(10):
  keys=[]
  n=count if not predicate else 128
  for j in range(n):
   s=int.from_bytes(hashlib.sha256(f'dot-ahc051-reachable-reuse-v1/{a.label}/{batch}/{j}'.encode()).digest()[:8],'big')
   assert s not in seen;seen.add(s);keys.append(s)
  f=w/f'{batch:02d}-seeds';f.write_text(''.join(f'{x}\n' for x in keys));sub=w/f'{batch:02d}'
  result=subprocess.run([t/'target/release/gen',f,'-v','-d',sub],text=True,capture_output=True,check=True)
  for q,s in zip(csv.DictReader(result.stdout.splitlines()),keys,strict=True):
   assert int(q['seed'])==s
   b=(sub/(q['file']+'.txt')).read_bytes()
   q.update(zip('NMK',b.splitlines()[0].decode().split(),strict=True))
   if predicate and not predicate(*(int(q[j]) for j in 'NMK')):continue
   h=sha(b);assert h not in known;known.add(h)
   q['file']=f'{len(rows):04d}';q['sha256']=h;q['cohort']=a.label
   (op/'in'/(q['file']+'.txt')).write_bytes(b); rows.append(q)
   if len(rows)==count:break
  if len(rows)==count:break
assert len(rows)==count
with (op/'metadata.csv').open('w') as f:
 w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
