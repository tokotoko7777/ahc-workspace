#!/usr/bin/env python3
"""Re-run official Rust tester on both exact frozen binaries; verify hashes and scores."""
import argparse,csv,json,re
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from bench import official,replay,sha
p=argparse.ArgumentParser()
for key in ('official','inputs','frozen','original','prior','out'):p.add_argument(key,type=Path)
p.add_argument('--jobs',type=int,default=7)
a=p.parse_args()
tools=a.official.resolve();cases=a.inputs.resolve()
prog={'new':a.frozen.resolve(),'old':a.original.resolve()}
records=[r for f in sorted(a.prior.glob('cases-*.csv')) for r in csv.DictReader(f.open())]
assert len(records)==5000
def check(f):
 first,rs=f
 out=a.out/f'proof-{first:04}.csv'
 if out.exists():
  lookup=list(csv.DictReader(out.open()))
  if len(lookup)==len(rs)*2 and all(r0['sha']==r1[r0['arm']+'_sha'] and r0['score']==r1[r0['arm']] for r0,r1 in zip(lookup,[v for v in rs for k in range(2)],strict=True)):
   return first,len(lookup),max(float(r['sec']) for r in lookup)
 records=[]
 for i,r in enumerate(rs,first):
  data=(cases/(r['file']+'.txt')).read_bytes()
  assert sha(data)==r['input_sha256']
  names=['old','new'] if i%2==0 else ['new','old']
  for k in names:
   answer,err,t=official(tools,prog[k],data)
   score=re.fullmatch(rb'Score = (\d+)\s*',err)
   assert score and int(score[1])==int(r[k])==replay(data,answer)['absolute']
   assert sha(answer)==r[k+'_sha'],(r['file'],k)
   records.append(dict(file=r['file'],arm=k,score=int(score[1]),sec=f'{t:.7f}',sha=sha(answer)))
 with out.with_suffix('.tmp').open('w') as f:
  w=csv.DictWriter(f,fieldnames=list(records[0]),lineterminator='\n');w.writeheader();w.writerows(records)
 out.with_suffix('.tmp').rename(out)
 return first,len(records),max(float(r['sec']) for r in records)
a.out.mkdir(parents=True,exist_ok=True)
total=0;maximum=0.
with ProcessPoolExecutor(max_workers=a.jobs) as ex:
 for first,c,s in ex.map(check,[(i,records[i:i+100]) for i in range(0,len(records),100)]):
  total+=c;maximum=max(maximum,s)
  if first%500==0:print(first,total,maximum,flush=True)
assert total==10000
summ=dict(authentic=len(records),official_scores=total,official_dialogue_hashes=total,maximum_either_arm=maximum)
(a.out/'summary.json').write_text(json.dumps(summ,indent=2)+'\n')
print(summ)
