#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,json,shutil
p=Path.cwd()
o=p/'publish/ahc056-capacity-formal'
r=p/'publish/ahc056-capacity-formal-raw'
assert not o.exists() and not r.exists()
for d in (o,r):d.mkdir(parents=True)
for f in ('README.md','RESULT.md','NEXT.md','INDEPENDENT_CONFIRMATION.md','INDEPENDENT_CONFIRMATION.json','PREDECLARED.md',
          'OFFICIAL_EVIDENCE.md','FROZEN_RUN.txt','EXECUTABLE_SHA256SUMS','LICENSE','bench.py','run_formal.sh','run_shard.py',
          'rank.py','rank_vector.py','serial_check.py','verify_pack.py','write_report.py','stage_formal.py','test.sh','generated.csv'):
 shutil.copy2(p/f,o/f)
for folder in ('source','audit'):shutil.copytree(p/folder,o/folder)
for name in ('generated.csv','FROZEN_RUN.txt'):shutil.copy2(p/name,r/name)
(o/'prior').mkdir()
fs=('i','seed','input_sha','base_archive','winner_raw','new_legal','new_within_limit','new_score','new_output_sha')
with (o/'prior/cases-prior47-minimal.csv').open('w',newline='')as f:
 writer=csv.DictWriter(f,fs,lineterminator='\n');writer.writeheader();n=0
 for g in sorted((p/'prior').glob('cases-*.csv')):
  for x in csv.DictReader(g.open()):
   writer.writerow({k:x[k] for k in fs});n+=1
 assert n==2000
for folder in ('official','in','outputs','results'):
 shutil.copytree(p/folder,r/folder)
(o/'runtime').mkdir()
for f in ('serial_indices.txt','serial-summary.json','serial.csv','serial.log'):
 if (p/'runtime'/f).is_file():shutil.copy2(p/'runtime'/f,o/'runtime'/f)
if (p/'serial-output').exists():shutil.copytree(p/'serial-output',r/'serial-output')
n=sum(1 for d in (r/'outputs').rglob('*.out'));assert n==4000,n
for d in (o,r):
 fs=sorted(q for q in d.rglob('*')if q.is_file())
 (d/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256(f.read_bytes()).hexdigest()}  {f.relative_to(d)}\n'for f in fs))
 print(d.name,len(fs)+1,max(f.stat().st_size for f in fs))
