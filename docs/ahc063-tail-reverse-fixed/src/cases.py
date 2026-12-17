import argparse,csv,hashlib,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('out',type=Path)
p.add_argument('--group',default='natural')
p.add_argument('--n',type=int,default=8)
p.add_argument('--gen',type=Path,default=Path('official/unpacked/tools/target/release/gen'))
p.add_argument('--N',type=int);p.add_argument('--M',type=int);p.add_argument('--C',type=int)
a=p.parse_args()
exclude=set()
for n in ('formal-seeds','previous-research-seeds'):
 f=Path('official',n+'.txt')
 if n=='formal-seeds':
  assert hashlib.sha256(f.read_bytes()).hexdigest()=='daf8cb67f5deb3bcb35e3d34b97a3b7b7a3ee8da1fe1cbe24f39389ad64a6c85'
 exclude.update(map(int,f.read_text().split()))
# Prior mixed-prefix uses the explicitly ranged seeds recorded in its own
# bench.py, with small input counts. Exclude extra range as well.
for s in (63121500,63121700,63122100):
 exclude.update(range(s,s+100))
exclude.update(range(1000))
for f in Path('../ahc063_repo/problems/ahc063').glob('*seeds.txt'):
 exclude.update(map(int,f.read_text().split()))
for f in Path('run').glob('*/seeds.txt'):exclude.update(map(int,f.read_text().split()))
a.out.mkdir(parents=True,exist_ok=False)
(a.out/'excluded-seeds.txt').write_text(''.join(f'{x}\n' for x in sorted(exclude)))
ss=[]
for j in range(a.n):
 i=int.from_bytes(hashlib.sha256(f'AHC063/bite-reverse/20261217/{a.group}/{j}'.encode()).digest()[:8],'big')
 assert i not in exclude
 ss.append(i);exclude.add(i)
(a.out/'seeds.txt').write_text(''.join(f'{x}\n' for x in ss))
cmd=[a.gen,a.out/'seeds.txt','-d',a.out/'in','-v']
for k in ('N','M','C'):
 v=getattr(a,k)
 if v is not None:cmd+=['--'+k,str(v)]
x=subprocess.run(cmd,text=True,capture_output=True,check=True)
(a.out/'gen.csv').write_text(x.stdout)
rows=list(csv.DictReader(x.stdout.splitlines()));assert [int(y['seed']) for y in rows]==ss
with (a.out/'meta.csv').open('w') as f:
 w=csv.DictWriter(f,[*rows[0],'input_sha256']);w.writeheader()
 for r in rows:w.writerow(dict(r,input_sha256=hashlib.sha256((a.out/'in'/f"{r['file']}.txt").read_bytes()).hexdigest()))
print(a.group,a.n,'verified seed exclusion',len(exclude))
