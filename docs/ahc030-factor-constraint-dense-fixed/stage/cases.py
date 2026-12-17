import argparse,csv,hashlib,re,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('directory',type=Path)
p.add_argument('--n',type=int,default=12)
p.add_argument('--group',default='factor-natural')
p.add_argument('--gen',type=Path,default=Path('../ahc030_support_active_20261216/tools/tools/target/release/gen'))
p.add_argument('--N',type=int)
p.add_argument('--M',type=int)
a=p.parse_args()
exclude=set()
found=0
for root in Path('..').glob('ahc030_*'):
 if root.resolve()==Path('.').resolve():
  allfiles=list(root.glob('run/*/seeds.txt'))+list(root.glob('run/*/excluded-seeds.txt'))
 else:
  allfiles=(f for f in root.rglob('*') if f.is_file() and (f.name in ('seed','seeds','seeds.txt','meta.csv','manifest.tsv','manifest.csv')
      or 'seed' in f.name.lower() or 'cohort_manifest' in f.name.lower()) and f.stat().st_size<3_000_000
      and not any(q in ('.git','target','in','raw','out','outputs','inputs') for q in f.relative_to(root).parts))
 for f in allfiles:
  try:s=f.read_text()
  except (OSError,UnicodeDecodeError):continue
  if f.suffix in ('.csv','.tsv'):
   sep='\t' if f.suffix=='.tsv' else ','
   for row in csv.DictReader(s.splitlines(),delimiter=sep):
    for k in ('seed','Seed','SEED'):
     if str(row.get(k,'')).isdecimal():exclude.add(int(row[k]))
  else:
   for x in re.findall(r'(?m)^\s*(\d{1,20})\s*$',s):exclude.add(int(x))
  found+=1
a.directory.mkdir(parents=True,exist_ok=False)
(a.directory/'excluded-seeds.txt').write_text(''.join(f'{x}\n' for x in sorted(exclude)))
seeds=[]
for j in range(a.n):
 s=int.from_bytes(hashlib.sha256(f'AHC030/factor-separator/20261217/{a.group}/{j}'.encode()).digest()[:8],'big')
 assert s not in exclude;exclude.add(s);seeds.append(s)
(a.directory/'seeds.txt').write_text(''.join(f'{x}\n' for x in seeds))
cmd=[str(a.gen),str(a.directory/'seeds.txt'),'-d',str(a.directory/'in'),'-v']
if a.N is not None:cmd+=['--N',str(a.N)]
if a.M is not None:cmd+=['--M',str(a.M)]
g=subprocess.run(cmd,text=True,capture_output=True,check=True)
(a.directory/'gen.csv').write_text(g.stdout)
rows=list(csv.DictReader(g.stdout.splitlines()));assert [int(r['seed']) for r in rows]==seeds
with (a.directory/'meta.csv').open('w') as f:
 w=csv.DictWriter(f,[*rows[0],'input_sha256']);w.writeheader()
 for r in rows:w.writerow(dict(r,input_sha256=hashlib.sha256((a.directory/'in'/f"{r['file']}.txt").read_bytes()).hexdigest()))
print(a.group,len(seeds),len(exclude),found)
