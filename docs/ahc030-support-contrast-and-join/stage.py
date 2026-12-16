#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,shutil
r=Path.cwd()
p=r/'checkpoints/ahc030-support-contrast-and-join'
raw=r/'checkpoints/ahc030-support-contrast-dev-raw'
assert not p.exists() and not raw.exists()
shutil.copytree('publication',p,ignore=shutil.ignore_patterns('__pycache__','*.pyc','*-arm.cpp'))
for x in ('source','results','manifests'):(p/x).mkdir()
arms=set()
for q in sorted((r/'results').glob('*/scores.csv')):
 name=q.parent.name;arms.update(z['arm'] for z in csv.DictReader(q.open()))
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
