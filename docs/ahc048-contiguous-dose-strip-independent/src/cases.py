#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('out',type=Path);p.add_argument('cohort');p.add_argument('--count',type=int,default=12)
p.add_argument('--K',type=int);p.add_argument('--T',type=int);p.add_argument('--D',type=int)
a=p.parse_args()
gen=Path('official/tools/target/release/gen')
formal=Path('official/formal-seeds.txt')
assert hashlib.sha256(formal.read_bytes()).hexdigest()=='e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04'
used=set(map(int,formal.read_text().split()))|set(range(5000))
for x in Path('prior').glob('*-seeds.txt'):used.update(map(int,x.read_text().split()))
for x in Path('prior').glob('*-seeds.csv'):used.update(int(t['seed']) for t in csv.DictReader(x.open()))
for x in Path('run').glob('*/seeds.txt'):used.update(map(int,x.read_text().split()))
seen=len(used); keys=[]
for i in range(a.count):
 seed=int.from_bytes(hashlib.sha256(f'AHC048/residual-dose-batch/20261217/{a.cohort}/{i}'.encode()).digest()[:8],'big')
 assert seed not in used;used.add(seed);keys.append(seed)
d=a.out;d.mkdir(parents=True,exist_ok=False)
(d/'seeds.txt').write_text(''.join(f'{t}\n' for t in keys))
cmd=[gen,d/'seeds.txt','-v','-d',d/'in']
for k in 'KTD':
 x=getattr(a,k)
 if x is not None:cmd += ['--'+k,str(x)]
r=subprocess.run(cmd,check=True,text=True,capture_output=True)
rows=list(csv.DictReader(r.stdout.splitlines()));assert [int(z['seed']) for z in rows]==keys
for z in rows:
 raw=(d/'in'/(z['file']+'.txt')).read_bytes()
 n,k,h,t,dd=map(int,raw.splitlines()[0].split())
 z.update(N=n,K=k,H=h,T=t,D=dd,sha256=hashlib.sha256(raw).hexdigest())
with (d/'meta.csv').open('w') as f:
 w=csv.DictWriter(f,rows[0].keys());w.writeheader();w.writerows(rows)
print(a.cohort,len(rows),'separated from',seen)
