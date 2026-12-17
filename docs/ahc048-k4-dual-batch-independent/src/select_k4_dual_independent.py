#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,shutil,sys
p,q=map(Path,sys.argv[1:])
x=list(csv.DictReader((p/'meta.csv').open()))
assert len(x)==128 and all(v['K']=='4' for v in x)
d=[z for z in x if int(z['T'])>=12004][:24]
assert len(d)==24
q.mkdir();(q/'in').mkdir()
for z in d:
    f=p/'in'/f"{z['file']}.txt"
    assert hashlib.sha256(f.read_bytes()).hexdigest()==z['sha256']
    shutil.copyfile(f,q/'in'/f.name)
with (q/'meta.csv').open('w') as f:
    w=csv.DictWriter(f,d[0].keys());w.writeheader();w.writerows(d)
(q/'seeds.txt').write_text(''.join(z['seed']+'\n' for z in d))
