#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess
from pathlib import Path
R=Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser();p.add_argument('cohort',type=Path);p.add_argument('cap',type=Path);p.add_argument('out',type=Path)
a=p.parse_args()
H=lambda b:hashlib.sha256(b).hexdigest()
out=[]
for z in csv.DictReader((a.cap/'captured.csv').open()):
    k=z['file'];d=a.cap/(k+'.out');g=a.cohort/'in'/(k+'.txt')
    assert H(d.read_bytes())==z['sol_sha']and H(g.read_bytes())==z['sha']
    data=subprocess.check_output([R/'build/reopen-width',g,d],timeout=30).splitlines()
    assert len(data)==int(z['D'])
    for x in data:
        r=dict(zip('day all redo1 redo2 redo3 beyond3 delayed0 delayed1 delayed2 delayed3'.split(),map(int,x.split()),strict=True))
        assert r['all']==r['redo1']+r['redo2']+r['redo3']+r['beyond3']
        out.append(z|r)
with a.out.open('w')as f:
    w=csv.DictWriter(f,fieldnames=list(out[0]),lineterminator='\n');w.writeheader();w.writerows(out)
keys=('all','redo1','redo2','redo3','beyond3')
sums=[sum(x[k]for x in out)for k in keys]
print(list(zip(keys,sums)))
print(list(zip(keys,[round(x/sums[0]*100,4) for x in sums])))
