#!/usr/bin/env python3
from pathlib import Path
import csv,json,sys,shutil
d,s=map(Path,sys.argv[1:3]);s.mkdir(parents=True,exist_ok=True)
if (d/'ordered.csv').is_file():
 for x in ('ordered.csv','summary.json'):shutil.copy2(d/x,s/x)
else:
 summary=json.loads((d/'frozen-run.json').read_text())
 assert summary['cases']==summary['processed']==3000 and summary['own_fixed']==879_929_320_642
 (s/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
 rows=list(csv.DictReader((d/'cases.csv').open()))
 assert len(rows)==3000
 fields='file score path actions redraws tester_wall_seconds'.split()
 with (s/'ordered.csv').open('w') as f:
  w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n')
  w.writeheader()
  for i,r in enumerate(rows):
   assert r['file']==f'{i:04d}'
   row={'file':r['file']}|{k:r['frozen_'+k]for k in fields[1:]}
   w.writerow(row)
