"""From a prespecified unforced 48, mask inputs where holding by an attack is impossible."""
import hashlib,os,sys,csv
from pathlib import Path
base,d=map(Path,sys.argv[1:])
used=set((base/'excluded.txt').read_text().split())|set((base/'development.txt').read_text().split())
for tag in ('natural','stress'):
    used|={r['seed'] for r in csv.DictReader((base/'seeds'/(tag+'.csv')).open())}
assert len(used)==3771
full=list(csv.DictReader((d/'confirm'/'meta.csv').open()))
assert len(full)==48==len({v['seed'] for v in full})
assert all(v['seed'] not in used for v in full)
active=d/'active';(active/'in').mkdir(parents=True,exist_ok=True)
good=[v for v in full if int(v['M'])>2 and int(v['U'])>1]
for v in good:
    data=(d/'confirm'/'in'/(v['file']+'.txt')).read_bytes()
    assert hashlib.sha256(data).hexdigest()==v['sha256']
    (active/'in'/(v['file']+'.txt')).write_bytes(data)
with (active/'meta.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=full[0].keys(),lineterminator='\n')
    w.writeheader();w.writerows(good)
print('unforced',len(full),'multi_level',len(good),'sha256',hashlib.sha256((active/'meta.csv').read_bytes()).hexdigest())
