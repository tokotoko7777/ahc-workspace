#!/usr/bin/env python3
import argparse,csv,hashlib,json,subprocess
from pathlib import Path
root=Path(__file__).resolve().parent.parent
old=root.parent/'ahc045_max_flow_20261217'
p=argparse.ArgumentParser();p.add_argument('name');p.add_argument('count',type=int)
p.add_argument('--M',type=int);p.add_argument('--L',type=int);p.add_argument('--W',type=int)
q=p.parse_args()
seen=set()
for src in [old,*[root.parent/'ahc045_max_core_20261217']]:
    prior=src/'history/excluded-used-seeds.txt'
    if prior.is_file():seen.update(map(int,prior.read_text().split()))
    for m in (src/'dev').glob('*/manifest.json'):
        v=json.loads(m.read_text()); seen.update(int(x['seed']) for x in v.get('rows',[]))
dest=root/'run'/q.name
dest.mkdir(parents=True)
seeds=[int.from_bytes(hashlib.sha256(f'AHC045-axis-condition-news-v1/20261217/{q.name}/{i}'.encode()).digest()[:8],'little') for i in range(q.count)]
assert len(set(seeds))==len(seeds) and not seen.intersection(seeds)
f=dest/'seeds.txt';f.write_text(''.join(f'{z}\n' for z in seeds))
opts=[w for name in ('M','L','W') if getattr(q,name) is not None for w in ('--'+name,str(getattr(q,name)))]
raw=subprocess.check_output([root/'build/gen',f,'-v','-d',dest/'in',*opts],text=True)
rows=list(csv.DictReader(raw.splitlines()))
assert [int(x['seed']) for x in rows]==seeds
for row in rows:
    b=(dest/'in'/(row['file']+'.txt')).read_bytes()
    row['input_sha']=hashlib.sha256(b).hexdigest()
with (dest/'manifest.csv').open('w')as f:
    w=csv.DictWriter(f,fieldnames=rows[0],lineterminator='\n');w.writeheader();w.writerows(rows)
