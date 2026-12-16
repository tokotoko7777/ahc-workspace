from pathlib import Path
import csv,hashlib,json,shutil
p=Path.cwd()
out=p/'checkpoints/ahc056-joint-label-routes'
raw=p/'checkpoints/ahc056-joint-label-routes-raw'
expected=json.loads((p/'publication/layout.json').read_text())
assert not out.exists() and not raw.exists()
shutil.copytree('publication',out,ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
for z in ('source','results','manifests'):(out/z).mkdir()
files=set()
for g,(cohort,n) in sorted(expected.items()):
 d=p/'results'/g
 rows=list(csv.DictReader((d/'scores.csv').open()));assert len(rows)==n,(g,len(rows),n)
 files.update(z['arm'] for z in rows if g not in ('fixed','afixed'))
 if g=='fixed':files.add('fixed')
 if g=='afixed':files.add('adaptiveFixed')
 shutil.copy2(d/'scores.csv',out/'results'/f'{g}.csv')
 for f in d.glob('pair-*.txt'):shutil.copy2(f,out/'results'/f.name)
 to=raw/'output'/g;to.mkdir(parents=True)
 for z in rows:
  name=f"{z['file']}.{z['arm']}.out";shutil.copy2(d/'raw'/name,to/name)
for z in sorted(files|{'unit'}):
 shutil.copy2(p/'build'/f'{z}.cpp',out/'source'/f'{z}.cpp')
shutil.copy2(p/'source/more-prior.cpp',out/'source/more-prior.cpp')
for g in sorted({k[0] for k in expected.values()}):
 d=p/'dev'/g
 shutil.copy2(d/'manifest.csv',out/'manifests'/f'{g}.csv')
 shutil.copy2(d/'seed.txt',out/'manifests'/f'{g}-generated-seeds.txt')
 shutil.copytree(d/'in',raw/'input'/g)
for pat in ('*.txt','fixed-q-lower-*.csv'):
 for f in (p/'results').glob(pat):shutil.copy2(f,out/'results'/f.name)
for d in (out,raw):
 fs=sorted(f for f in d.rglob('*')if f.is_file())
 (d/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256(f.read_bytes()).hexdigest()}  {f.relative_to(d)}\n' for f in fs))
 print(d.name,len(fs)+1,max(f.stat().st_size for f in fs))
