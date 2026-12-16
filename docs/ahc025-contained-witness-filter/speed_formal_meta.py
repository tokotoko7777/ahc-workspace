#!/usr/bin/env python3
"""Record exact case manifest from previous verified audit; never used to choose code."""
import argparse,csv,hashlib
from pathlib import Path
p=argparse.ArgumentParser()
for k in ('prior','inputs','out'):p.add_argument(k,type=Path)
a=p.parse_args()
meta=[r for f in sorted(a.prior.glob('cases-*.csv')) for r in csv.DictReader(f.open())]
assert len(meta)==5000
h=hashlib.sha256()
with a.out.open('w') as f:
 fields=['file','seed','N','D','Q','input_sha256','previous_dialogue_sha256','previous_score','previous_seconds']
 w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n')
 w.writeheader()
 for i,r in enumerate(meta):
  assert r['file']==f'{i:04d}'
  d=(a.inputs/(r['file']+'.txt')).read_bytes()
  assert hashlib.sha256(d).hexdigest()==r['input_sha256']
  h.update(d)
  w.writerow({**{k:r[k] for k in fields[:-3]},'previous_dialogue_sha256':r['candidate_output_sha256'],'previous_score':r['candidate_score'],'previous_seconds':r['candidate_seconds']})
assert h.hexdigest()=='b62d14f9d307992485fc99877aec2444c08b4ebff4e05ecb510940fcd552037e'
