#!/usr/bin/env python3
import argparse,csv,hashlib,json,subprocess,tempfile
from pathlib import Path
from replay import replay,parse
p=argparse.ArgumentParser()
for k in ('cohort','answer','vis','out','new'):p.add_argument(k,type=Path)
a=p.parse_args()
items=json.loads((a.cohort/'manifest.json').read_text())
a.new.mkdir(exist_ok=True,parents=True)
with a.out.open('w') as o,tempfile.TemporaryDirectory() as t:
 f=Path(t)/'a.txt'
 w=csv.DictWriter(o,fieldnames=list(items[0])+['arm','on_tape','reassigned','relaxed_all_dates','unchanged_geometry','latest_start_days','next_sha'],lineterminator='\n');w.writeheader()
 for r in items:
  stem=r['file'];inp=a.cohort/'in'/f'{stem}.txt';raw=inp.read_bytes()
  assert hashlib.sha256(raw).hexdigest()==r['input_sha']
  _,H,W,root,g,crops=parse(raw)
  available={}
  for j,(s,d) in enumerate(crops):available.setdefault(d,[]).append((s,j+1))
  for day in available.values():day.sort()
  for name in ('longtail','index'):
   ans=(a.answer/f'{stem}.{name}.0.out').read_bytes()
   before,_,_,_=replay(raw,ans);v=list(map(int,ans.split()))
   jobs=list(zip(v[1::4],v[2::4],v[3::4],v[4::4],strict=True));v2=jobs[:];ids={}
   for i,(j,y,x,p) in enumerate(jobs):ids.setdefault(crops[j-1][1],[]).append(i)
   upper=0
   for d,positions in ids.items():
    order=sorted(positions,key=lambda j:(jobs[j][3],j),reverse=True)
    pool=available[d];upper+=sum(d-s+1 for s,j in pool[:len(order)])
    stack=[];at=len(pool)
    for k in order:
     _,y,x,p=jobs[k]
     while at and pool[at-1][0]>=p:
      at-=1;stack.append(pool[at])
     assert stack
     _,j=stack.pop();v2[k]=(j,y,x,p)
   assert all(a[1:]==b[1:] and crops[a[0]-1][1]==crops[b[0]-1][1] for a,b in zip(jobs,v2,strict=True))
   output=(str(len(v2))+'\n'+'\n'.join(' '.join(map(str,x)) for x in v2)+'\n').encode()
   actual,area,early,_=replay(raw,output)
   assert before<=actual<=25*upper
   f.write_bytes(output)
   assert subprocess.check_output([a.vis.resolve(),inp.resolve(),f],text=True).strip()==f'Score = {actual}'
   (a.new/f'{stem}.{name}.out').write_bytes(output)
   w.writerow(r|dict(arm=name,on_tape=before,reassigned=actual,relaxed_all_dates=25*upper,
                    unchanged_geometry=True,latest_start_days=early,next_sha=hashlib.sha256(output).hexdigest()))
