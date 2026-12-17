#!/usr/bin/env python3
"""Assemble one case metadata table without looking at solver outputs."""
import argparse,csv,hashlib,shutil
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('out',type=Path);p.add_argument('dirs',type=Path,nargs=4);a=p.parse_args()
a.out.mkdir();(a.out/'in').mkdir()
m=[]
for k,d in zip((5,7,13,20),a.dirs,strict=True):
    z=list(csv.DictReader((d/'meta.csv').open()))
    assert len(z)==3 and all(int(r['K'])==k for r in z)
    for r in z:
        x=d/'in'/f"{r['file']}.txt"
        assert hashlib.sha256(x.read_bytes()).hexdigest()==r['sha256']
        r['file']='K'+r['K']+'_'+r['file']
        shutil.copyfile(x,a.out/'in'/f"{r['file']}.txt")
        m.append(r)
assert len({x['seed'] for x in m})==12
with (a.out/'meta.csv').open('w') as f:
    q=csv.DictWriter(f,m[0].keys());q.writeheader();q.writerows(m)
(a.out/'seeds.txt').write_text(''.join(r['seed']+'\n' for r in m))
