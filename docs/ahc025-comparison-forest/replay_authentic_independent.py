#!/usr/bin/env python3
"""Recheck all recovered original inputs and two reconstructed-source outputs."""
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from bench import independent_live,replay,sha
import argparse,csv,json,statistics
p=argparse.ArgumentParser()
for k in ('cases','previous','incumbent','candidate','out'):p.add_argument(k,type=Path)
p.add_argument('--jobs',type=int,default=7)
a=p.parse_args()
cases=a.cases.resolve();cold=a.incumbent.resolve();cnew=a.candidate.resolve()
prev=[r for t in sorted(a.previous.glob('cases-*.csv')) for r in csv.DictReader(t.open())]
assert len(prev)==5000 and [r['file'] for r in prev]==[f'{i:04d}' for i in range(5000)]
def solve(job):
 i,r=job
 x=(cases/(r['file']+'.txt')).read_bytes();assert sha(x)==r['input_sha256']
 old=(cold,'old');new=(cnew,'new')
 row={x0:r[x0] for x0 in ('file','seed','N','D','Q','input_sha256','eijirou_absolute')}
 for exe,k in ((old,new) if i%2==0 else (new,old)):
  out,t=independent_live(exe,x)
  row[k]=replay(x,out)['absolute']
  row[k+'_sha']=sha(out)
  row[k+'_sec']=round(t,7)
 row['old_previous_same']=int(row['old_sha']==r['candidate_output_sha256'] and row['old']==int(r['candidate_score']))
 return row
a.out.mkdir(parents=True,exist_ok=True)
R=[]
with ProcessPoolExecutor(max_workers=a.jobs) as ex:
 for i,row in enumerate(ex.map(solve,enumerate(prev),chunksize=8)):
  R.append(row)
  if i%100==99 or i==4999:
   with (a.out/f'cases-{i+1-len(R):04d}.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=list(row),lineterminator='\n');w.writeheader();w.writerows(R)
   R=[]
   if i%500==499:print(i+1,flush=True)
rows=[r for f in sorted(a.out.glob('cases-*.csv')) for r in csv.DictReader(f.open())]
assert len(rows)==5000
def summarize(rr):
 old=sum(int(r['old']) for r in rr);new=sum(int(r['new']) for r in rr)
 d=[int(r['new'])-int(r['old']) for r in rr]
 return dict(n=len(rr),absolute_old=old,absolute_recovered=new,old_vs_previous_exact=sum(int(r['old_previous_same']) for r in rr),
   recovered_vs_old=[sum(x<0 for x in d),sum(x==0 for x in d),sum(x>0 for x in d)],
   old_recovered_exact=sum(r['old_sha']==r['new_sha'] for r in rr),
   beats_winner_absolute=sum(int(r['eijirou_absolute'])>=0 and int(r['new'])<int(r['eijirou_absolute']) for r in rr),
   time_recovered_max=max(float(r['new_sec']) for r in rr),time_recovered_median=statistics.median(float(r['new_sec']) for r in rr))
s={}
for name,fn in [('all',lambda n,d,q:True),('low',lambda n,d,q:q<3*n),('mid',lambda n,d,q:3*n<=q<10*n),('high',lambda n,d,q:q>=10*n)]:
 s[name]=summarize([r for r in rows if fn(int(r['N']),int(r['D']),int(r['Q']))])
(a.out/'summary.json').write_text(json.dumps(s,indent=2)+'\n')
print(json.dumps(s,indent=2))
