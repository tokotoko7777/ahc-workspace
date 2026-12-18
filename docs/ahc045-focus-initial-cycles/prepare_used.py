#!/usr/bin/env python3
from pathlib import Path
import json, sys, subprocess, hashlib, shutil
root=Path(sys.argv[1]).resolve()
store=Path(__file__).resolve().parent
g=root/'materials/tools/target/release/gen'
rows=json.loads((store/'old_dev_manifest.json').read_text())
target=root/'evidence/tests'
target.mkdir(parents=True,exist_ok=True)
inp=root/'dev';inp.mkdir(exist_ok=True)
for name,flags in [('v3_nat',[]),('v3_thin',['--M','92','--L','4','--W','1830'])]:
 sub=inp/name;sub.mkdir(exist_ok=True)
 run=[r for r in rows if r['split']==name]
 (sub/'seeds.txt').write_text(''.join(f"{r['seed']}\n" for r in run))
 subprocess.run([str(g),str(sub/'seeds.txt'),'-d',str(sub/'in'),*flags],check=True)
 for r in run:
  p=sub/'in'/(r['file']+'.txt')
  assert hashlib.sha256(p.read_bytes()).hexdigest()==r['sha256'],p
shutil.copyfile(store/'old_dev_manifest.json',inp/'original.json')
for f in ('independent.py', 'solver_time.cpp'):
 if store/f != target/f:shutil.copyfile(store/f,target/f)
print(len(rows),'original reused inputs verified')

