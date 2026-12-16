#!/usr/bin/env python3
"""Create a compact Git-suitable 5,000-row leaderboard evidence table."""
from pathlib import Path
import argparse,csv,json
p=argparse.ArgumentParser()
for k in ('relative','rust','out'):p.add_argument(k,type=Path)
a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
src=[r for f in sorted(a.relative.glob('cases-*.csv')) for r in csv.DictReader(f.open())]
assert len(src)==5000
rst={}
for f in sorted(a.rust.glob('proof-*.csv')):
 for r in csv.DictReader(f.open()):
  key=(r['file'],r['arm']);assert key not in rst
  rst[key]=r
assert len(rst)==10000
keys=('file','input_sha256','incumbent_absolute','candidate_absolute','incumbent_dialogue_sha256','candidate_dialogue_sha256',
      'incumbent_common','candidate_common','winner_common','winner_absolute','incumbent_rust_sec','candidate_rust_sec')
for k in range(0,5000,500):
 with (a.out/f'cases-{k:04d}.csv').open('w') as f:
  w=csv.DictWriter(f,fieldnames=keys,lineterminator='\n');w.writeheader()
  for r in src[k:k+500]:
   i=r['file'];o,z=rst[i,'old'],rst[i,'new']
   assert o['sha']==r['incumbent_output_sha256'] and z['sha']==r['candidate_output_sha256']
   assert o['score']==r['incumbent_score'] and z['score']==r['candidate_score']
   vals=(i,r['input_sha256'],o['score'],z['score'],o['sha'],z['sha'],r['incumbent_added'],r['candidate_added'],
           r['candidate_winner_added'],r['eijirou_absolute'],o['sec'],z['sec'])
   w.writerow(dict(zip(keys,vals,strict=True)))
