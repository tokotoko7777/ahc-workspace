"""Use the complete second run of both development groups that overlapped on CPU1."""
from pathlib import Path
import csv,sys
for v,ids in [(2,[19,20,21,22,23]),(3,[0,1])]:
 def read(p):
  return list(csv.DictReader(open('results/'+p+'.csv')))
 name=f'v{v}-d{v}_nat'
 rows=read(name)
 replace={int(i):read((f'solo2' if v==2 and i in (19,20) else f'rerun{v}')+f'-d{v}_nat-{i}') for i in ids}
 for i,z in replace.items():
  orig=[r for r in rows if int(r['file'])==i]
  assert len(z)==len(orig)==v+4
  for a,b in zip(orig,z):
   for k in ['seed','file','arm','input_sha']:assert a[k]==b[k]
   assert float(b['wall'])-float(b['solver_cpu'])<.15,b['wall']
 with open('results/isolate-'+name+'.csv','w') as f:
  w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader()
  for r in rows:
   i=int(r['file'])
   if i in replace:w.writerow(next(b for b in replace[i] if r['arm']==b['arm']))
   else:w.writerow(r)
