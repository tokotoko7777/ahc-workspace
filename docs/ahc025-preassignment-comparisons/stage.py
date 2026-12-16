#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,json,shutil,sys
r=Path.cwd()
out=r/'checkpoints/ahc025-preassignment-comparisons'
raw=r/'checkpoints/ahc025-preassignment-development-raw'
assert not out.exists() and not raw.exists()
shutil.copytree(r/'publication',out,ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
for g in ('source','results','manifests'):(out/g).mkdir()
for s in sorted((r/'build').glob('*.cpp')):shutil.copy2(s,out/'source'/s.name)
(root:=out/'source/trace').mkdir()
for s in sorted((r/'build/window-audit').glob('*.cpp')):shutil.copy2(s,root/s.name)
for x in sorted((r/'dev').glob('*/manifest.json')):
 key=x.parent.name
 shutil.copy2(x,out/'manifests'/f'{key}.json')
 shutil.copytree(x.parent,raw/'input'/key)
for f in sorted((r/'results').iterdir()):
 if f.is_dir() and f.name.endswith('_raw'):shutil.copytree(f,raw/'output'/f.name)
 if f.is_file() and f.suffix in ('.csv','.json','.txt'):
    shutil.copy2(f,out/'results'/f.name)
    assert f.stat().st_size<850_000,(f,f.stat().st_size)
def seal(q):
 files=[f for f in sorted(q.rglob('*')) if f.is_file()]
 (q/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256(f.read_bytes()).hexdigest()}  {f.relative_to(q).as_posix()}\n' for f in files))
 print(q.name,len(files)+1,max(f.stat().st_size for f in files))
seal(out);seal(raw)
