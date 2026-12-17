#!/usr/bin/env python3
"""Select first six T-eligible ordinary official-gen K4 inputs without scoring."""
import csv,shutil,sys,hashlib
from pathlib import Path
a,b=map(Path,sys.argv[1:]); b.mkdir(); (b/'in').mkdir()
xs=list(csv.DictReader((a/'meta.csv').open()))
assert len(xs)==64 and all(x['K']=='4' for x in xs)
r=[x for x in xs if int(x['T'])>=12004][:6]
assert len(r)==6
for v in r:
    f=a/'in'/f"{v['file']}.txt"
    assert hashlib.sha256(f.read_bytes()).hexdigest()==v['sha256']
    shutil.copyfile(f,b/'in'/f.name)
with (b/'meta.csv').open('w') as f:
    w=csv.DictWriter(f,r[0].keys());w.writeheader();w.writerows(r)
(b/'seeds.txt').write_text(''.join(x['seed']+'\n' for x in r))
print('first 6 of',['file:'+x['file'] for x in r])
