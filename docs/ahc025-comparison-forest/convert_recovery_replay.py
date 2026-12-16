#!/usr/bin/env python3
from pathlib import Path
import argparse,csv
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('output',type=Path)
a=p.parse_args()
a.output.mkdir(parents=True,exist_ok=True)
xs=list(sorted(a.source.glob('cases-*.csv')))
assert len(xs)==50
for f in xs:
 with f.open() as fo,(a.output/f.name.replace('cases-','full-')).open('w') as out:
  source=csv.DictReader(fo)
  cols=['file','seed','N','D','Q','input_sha256']
  fields=cols+['arm','score','seconds','output_sha256']
  w=csv.DictWriter(out,fieldnames=fields,lineterminator='\n');w.writeheader()
  for row in source:
   for k,name in [('old','incumbent'),('new','candidate')]:
    w.writerow(dict({x:row[x] for x in cols},arm=name,score=row[k],seconds=row[k+'_sec'],output_sha256=row[k+'_sha']))
