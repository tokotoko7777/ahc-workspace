"""Reconstruct the previous independently verified arm from a pinned case report."""
import csv,sys
from pathlib import Path
folder,out=map(Path,sys.argv[1:])
out.mkdir(parents=True,exist_ok=True)
seen=set()
extras=['absolute','wrong','placement','measure_cost','queries','seconds','live_seconds','board_sha256','trace_sha256','stdout_sha256']
fields=['file','seed','L','N','S','arm','input_sha256',*extras]
for i,q in enumerate(sorted(folder.glob('cases-*.csv'))):
 with (out/f'full-{i:03d}.csv').open('w') as f:
  w=csv.DictWriter(f,fields,lineterminator='\n')
  w.writeheader()
  for r in csv.DictReader(q.open()):
   assert r['file'] not in seen
   seen.add(r['file'])
   d={k:r[k] for k in ('file','seed','L','N','S','input_sha256')}
   d.update({k:r['dense_'+k] for k in extras})
   w.writerow(dict(d,arm='dense'))
assert len(seen)==3000
