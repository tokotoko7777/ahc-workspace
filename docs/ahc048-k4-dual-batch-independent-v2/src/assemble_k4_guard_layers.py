#!/usr/bin/env python3
import argparse,csv,hashlib,shutil
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('out',type=Path);p.add_argument('dirs',type=Path,nargs=4);a=p.parse_args()
a.out.mkdir();(a.out/'in').mkdir()
m=[]
for d in a.dirs:
    z=list(csv.DictReader((d/'meta.csv').open()));assert len(z)==1
    r=z[0];x=d/'in'/f"{r['file']}.txt"
    assert hashlib.sha256(x.read_bytes()).hexdigest()==r['sha256']
    r['file']='K'+r['K']+'_'+r['file']
    assert r['K']!='4';shutil.copyfile(x,a.out/'in'/f"{r['file']}.txt")
    m.append(r)
assert len({x['seed'] for x in m})==4
with (a.out/'meta.csv').open('w') as f:
    q=csv.DictWriter(f,m[0].keys());q.writeheader();q.writerows(m)
(a.out/'seeds.txt').write_text(''.join(r['seed']+'\n' for r in m))
