#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess
from pathlib import Path
R=Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser();p.add_argument('out',type=Path);p.add_argument('count',type=int)
for x in ('D','N','E'):p.add_argument('--'+x,type=int)
a=p.parse_args();d=a.out.resolve();d.mkdir(parents=True)
ss=[int.from_bytes(hashlib.sha256(f'AHC031/joint-rail-wedge/20261217/{d.name}/{i}'.encode()).digest()[:8],'little') for i in range(a.count)]
assert len(set(ss))==len(ss)
f=d/'seeds.txt';f.write_text(''.join(f'{i}\n'for i in ss))
flags=[u for x in ('D','N','E')if getattr(a,x)is not None for u in ('--'+x,str(getattr(a,x)))]
raw=subprocess.check_output([R/'build/gen',f,'--verbose',*flags],cwd=d,text=True)
rs=list(csv.DictReader(raw.splitlines()))
for i,r in enumerate(rs):
    j=r['file']; data=(d/'in'/(j+'.txt')).read_bytes()
    W,D,N,*v=map(int,data.split())
    assert W==1000 and int(r['seed'])==ss[i] and len(v)==D*N
    slack=[W*W-sum(v[z*N:(z+1)*N])for z in range(D)]
    r.update(D=D,N=N,slack=min(slack),sha=hashlib.sha256(data).hexdigest())
with (d/'manifest.csv').open('w')as f:
    w=csv.DictWriter(f,fieldnames=list(rs[0]),lineterminator='\n');w.writeheader();w.writerows(rs)
