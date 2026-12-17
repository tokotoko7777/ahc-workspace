from pathlib import Path
import csv,hashlib,subprocess,sys,re,tempfile
base=Path(__file__).resolve().parents[1]
workspace=base.parent
gen=Path(sys.argv[1]).resolve()
older=workspace/'ahc030_support_active_20261216/official/seeds'
n=older.read_bytes()
assert hashlib.sha256(n).hexdigest()=='45933552af3c557ff53d4e1397ef9fe10cedea89f10fe8140ceb489569dacea2'
exclude=set(map(int,n.split()));assert len(exclude)==3000
official_count=len(exclude)
for root in workspace.glob('ahc030_*'):
 if root==base:continue
 for f in root.rglob('*'):
  rel=f.relative_to(root).parts
  if any(p in {'.git','target','in','out','output','raw','__pycache__','inputs'} for p in rel):continue
  if not f.is_file() or f.stat().st_size>2_000_000:continue
  if f.suffix not in {'.csv','.tsv'} and ('seed' not in f.name.lower() or f.suffix not in ('','.txt')):continue
  try:s=f.read_text()
  except (OSError,UnicodeError):continue
  if f.suffix in {'.csv','.tsv'}:
   for row in csv.DictReader(s.splitlines(),delimiter='\t' if f.suffix=='.tsv' else ','):
    for key in ('seed','Seed','SEED'):
     x=str(row.get(key,''))
     if x.isdecimal():exclude.add(int(x))
  else:
   for x in re.findall(r'(?m)^\s*(\d{1,20})\s*$',s):exclude.add(int(x))
out=base/'run/cohort';(out/'in').mkdir(parents=True,exist_ok=False);(out/'public').mkdir()
(out/'excluded-seeds.txt').write_text(''.join(f'{x}\n' for x in sorted(exclude)))
fixed=[(10,2,.01),(12,4,.15),(15,8,.05),(17,12,.20),(20,18,.05),(20,18,.19)]
rows=[];hseen=set();pseen=set()
for scope,i,fix in [('natural',i,None) for i in range(12)]+[('stress',i,f) for i,f in enumerate(fixed)]:
 name=f'{scope}-{i:02d}'
 seed=int.from_bytes(hashlib.sha256(f'AHC030/periodic-opening-batch/v1/20261217/{name}'.encode()).digest()[:8],'big')
 assert seed not in exclude;exclude.add(seed)
 with tempfile.TemporaryDirectory(dir=base/'run') as td:
  d=Path(td);p=d/'seed';p.write_text(f'{seed}\n')
  args=[] if fix is None else [str(v) for p in zip(['--N','--M','--eps'],fix) for v in p]
  z=subprocess.run([gen,p,'-d',d/'in','-v',*args],check=True,capture_output=True,text=True)
  rr=list(csv.DictReader(z.stdout.splitlines()))
  assert len(rr)==1
  row=rr[0];assert int(row['seed'])==seed
  b=(d/'in'/f"{row['file']}.txt").read_bytes()
 public=b''.join(b.splitlines(keepends=True)[:1+int(row['M'])])
 h=hashlib.sha256(b).hexdigest();p=hashlib.sha256(public).hexdigest()
 assert h not in hseen and p not in pseen
 hseen.add(h);pseen.add(p)
 (out/'in'/f'{name}.txt').write_bytes(b);(out/'public'/f'{name}.txt').write_bytes(public)
 rows.append(dict(row,file=name,stratum=scope,input_sha256=h,public_sha256=p))
with (out/'cases.csv').open('w') as f:
 w=csv.DictWriter(f,list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
print(len(rows),'disjoint new cases; original',official_count,'total exclusions',len(exclude)-len(rows))
