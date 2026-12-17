import argparse,csv,hashlib,re,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('directory',type=Path)
p.add_argument('--n',type=int,default=8)
p.add_argument('--group',default='fixed-discovery')
p.add_argument('--gen',type=Path,default=Path('../ahc056_live_state_20261216/tools/tools/target/release/gen'))
p.add_argument('--history',type=Path,default=Path('..'))
a=p.parse_args()
a.directory.mkdir(parents=True,exist_ok=False)
exclude=set()
for root in a.history.glob('ahc056_*'):
 if root.resolve()==Path('.').resolve():
  history=list(root.glob('run/*/seeds.txt'))+list(root.glob('run/*/excluded-seeds.txt'))
 else:
  history=(x for x in root.rglob('*') if x.is_file() and ('seed' in x.name.lower() or 'input_manifest' in x.name.lower()) and x.stat().st_size<3000000 and not any(y in ('target','.git','in','out','inputs','outputs') for y in x.relative_to(root).parts))
 for src in history:
  if 'manifest' in src.name and 'input' not in src.name:continue
  try:
   s=src.read_text()
  except (UnicodeDecodeError,OSError):
   continue
  if src.suffix in ('.csv','.tsv'):
   sep='\t' if src.suffix=='.tsv' else ','
   for row in csv.DictReader(s.splitlines(),delimiter=sep):
    for k in ('seed','Seed','SEED'):
     if str(row.get(k,'')).isdecimal():exclude.add(int(row[k]))
  else: 
   for x in re.findall(r'(?m)^\s*(\d{1,20})\s*$',s):exclude.add(int(x))
(a.directory/'excluded-seeds.txt').write_text(''.join(f'{x}\n' for x in sorted(exclude)))
seeds=[]
for j in range(a.n):
 s=int.from_bytes(hashlib.sha256(f'AHC056/context-symbol/20261217/{a.group}/{j}'.encode()).digest()[:8],'big')
 assert s not in exclude
 exclude.add(s);seeds.append(s)
(a.directory/'seeds.txt').write_text(''.join(f'{x}\n' for x in seeds))
gen=subprocess.run([str(a.gen),str(a.directory/'seeds.txt'),'-d',str(a.directory/'in'),'-v'],check=True,text=True,capture_output=True)
(a.directory/'gen.csv').write_text(gen.stdout)
with (a.directory/'input.tsv').open('w') as f:
 print('case\tseed\tsha256',file=f)
 for k,s in enumerate(seeds):
  n=f'{k:04}.txt'
  print(n,s,hashlib.sha256((a.directory/'in'/n).read_bytes()).hexdigest(),sep='\t',file=f)
