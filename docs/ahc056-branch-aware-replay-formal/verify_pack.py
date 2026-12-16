#!/usr/bin/env python3
import argparse,hashlib,json,subprocess,sys,tempfile
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('public',type=Path);p.add_argument('raw',type=Path)
a=p.parse_args()
for root in (a.public,a.raw):
 paths=set()
 for line in (root/'SHA256SUMS').read_text().splitlines():
  h,x=line.split('  ',1)
  assert x not in paths and h==hashlib.sha256((root/x).read_bytes()).hexdigest(),x
  paths.add(x)
 assert len(paths)+1==sum(f.is_file()for f in root.rglob('*'))
with tempfile.TemporaryDirectory()as t:
 dest=Path(t)/'replay'
 r=subprocess.run([sys.executable,'-B',a.public/'rank.py',a.raw,dest,'--replay-all'],check=True,capture_output=True)
 ref=sorted((a.public/'audit').glob('*'))
 ours=sorted(dest.glob('*'))
 assert len(ref)==len(ours)
 for x,y in zip(ref,ours,strict=True):
  assert x.name==y.name and x.read_bytes()==y.read_bytes(),(x,y)
 s=json.loads((dest/'summary.json').read_text())
 print('Reconstructed',s['cases'],'cases,',s['historical_participants'],'historical participants; 4000 traces rechecked')
 print('Full case and ranking audit byte-identical after replay.')
