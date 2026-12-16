from pathlib import Path
import csv,hashlib,shutil
r=Path.cwd()
p=r/'checkpoints/ahc030-frontier-projection'
raw=r/'checkpoints/ahc030-frontier-projection-dev-raw'
assert not p.exists() and not raw.exists()
shutil.copytree('publication',p,ignore=shutil.ignore_patterns('__pycache__','*.pyc','*-arm.cpp'))
for x in ('source','results','manifests'):(p/x).mkdir()
expected={'medium':112,'large':200,'natural':360,'rep-large':160,'rep-natural':200,'reprobe':28}
assert {z.parent.name for z in (r/'results').glob('*/scores.csv') if z.parent.name!='probe'}==set(expected)
arms=set()
for q in sorted((r/'results').glob('*/scores.csv')):
 name=q.parent.name
 if name=='probe':continue
 rows=list(csv.DictReader(q.open()))
 assert len(rows)==expected[name],(name,len(rows),expected[name])
 assert all(z['solved']=='1' and float(z['seconds'])<3. for z in rows)
 arms.update(z['arm'] for z in rows)
 shutil.copy2(q,p/'results'/f'{name}.csv')
 shutil.copytree(q.parent/'raw',raw/'output'/name)
for n in sorted(arms):
 shutil.copy2(r/'build'/f'{n}.cpp',p/'source'/f'{n}.cpp')
for q in sorted((r/'dev').glob('*/meta.csv')):
 name=q.parent.name
 shutil.copy2(q,p/'manifests'/f'{name}.csv')
 shutil.copytree(q.parent/'in',raw/'input'/name)
for q in sorted((r/'results').iterdir()):
 if q.is_file():shutil.copy2(q,p/'results'/q.name)
for s in (p,raw):
 f=sorted(z for z in s.rglob('*') if z.is_file())
 (s/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256(x.read_bytes()).hexdigest()}  {x.relative_to(s)}\n' for x in f))
 print(s.name,len(f)+1,max(x.stat().st_size for x in f))
