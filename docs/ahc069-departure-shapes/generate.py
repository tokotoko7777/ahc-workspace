#!/usr/bin/env python3
import argparse,csv,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('gen',type=Path);p.add_argument('out',type=Path)
p.add_argument('start',type=int);p.add_argument('n',type=int)
a=p.parse_args();root=a.out.resolve();root.mkdir(parents=True,exist_ok=True)
s=[str(a.start+i) for i in range(a.n)]
q=root/'seeds';q.write_text('\n'.join(s)+'\n')
subprocess.run([a.gen.resolve(),q,'--dir',root/'in'],cwd=root,check=True,capture_output=True)
with (root/'meta.csv').open('w') as f:
 w=csv.writer(f,lineterminator='\n');w.writerow(['file','seed','R','ponds'])
 for j,k in enumerate(s):
   z=f'{j:04d}';r=(root/'in'/(z+'.txt')).read_bytes().splitlines()
   n,m,x=r[0].decode().split();assert n=='50' and m=='1000'
   w.writerow([z,k,x,sum(t.count(b'#') for t in r[1:51])])

