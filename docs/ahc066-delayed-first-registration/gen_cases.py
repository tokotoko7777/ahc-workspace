#!/usr/bin/env python3
import argparse,csv,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('gen',type=Path);p.add_argument('out',type=Path)
p.add_argument('start',type=int);p.add_argument('n',type=int)
r=p.parse_args();root=r.out.resolve();root.mkdir(parents=True,exist_ok=True)
seeds=[str(r.start+i) for i in range(r.n)]
ss=root/'seeds';ss.write_text('\n'.join(seeds)+'\n')
subprocess.run([r.gen.resolve(),ss,'--dir',root/'in'],cwd=root,check=True,capture_output=True)
with (root/'meta.csv').open('w') as f:
 w=csv.writer(f,lineterminator='\n');w.writerow(['file','seed','N','M','T'])
 for j,s in enumerate(seeds):
  case=f'{j:04d}';q=root/'in'/(case+'.txt')
  w.writerow([case,s,*q.read_text().splitlines()[0].split()])

