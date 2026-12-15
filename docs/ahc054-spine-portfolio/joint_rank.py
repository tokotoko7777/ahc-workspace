#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,hashlib,json,statistics
from audit import SHA,CASE_COUNT,EXPECTED_CASES,WINNER,WINNER_SCORE,load_table,relative,sha
P=argparse.ArgumentParser()
for k in ('archive','cases','out'):P.add_argument(k,type=Path)
P.add_argument('arms',nargs='+',help="arm=reproduction output directory")
a=P.parse_args()
loc={k:a.archive/('official-'+k+'.'+ext) for k,ext in [('seeds','txt'),('inputs','csv'),('scores','csv'),('ranks','json')]}
for k,p in loc.items():assert sha(p)==SHA[k],k
meta=list(csv.DictReader(loc['inputs'].open()))
assert len(meta)==CASE_COUNT and [m['file'] for m in meta]==[f'{i:04d}' for i in range(CASE_COUNT)]
assert [m['seed'] for m in meta]==loc['seeds'].read_text().splitlines()
rank=json.loads(loc['ranks'].read_text())
assert [u['UserScreenName'] for u in rank if u['Place']==1]==[WINNER]
digest=hashlib.sha256()
def case_hash(m):
 raw=(a.cases/(m['file']+'.txt')).read_bytes();digest.update(raw)
 n=int(raw.splitlines()[0].split()[0])
 assert n==int(m['N']) and sum(row.count(b'T') for row in raw.splitlines()[1:n+1])==int(m['K'])
 return hashlib.sha256(raw).hexdigest()
for m in meta:m['input_sha256']=case_hash(m)
assert digest.hexdigest()==EXPECTED_CASES
matrix=load_table(loc['scores'])
assert len(matrix)==1190 and all(len(r)==CASE_COUNT for r in matrix.values())
basis=list(map(max,zip(*matrix.values(),strict=True)))
assert relative(matrix[WINNER],basis)==WINNER_SCORE
base_ranking={k:relative(m,basis) for k,m in matrix.items()}
assert max(base_ranking,key=base_ranking.get)==WINNER
arms={}
for arg in a.arms:
 name,path=arg.split('=',1);p=Path(path)
 rows=list(csv.DictReader((p/'ordered.csv').open()))
 s=json.loads((p/'summary.json').read_text())
 assert len(rows)==s['cases']==s['processed']==CASE_COUNT
 assert s['source_sha256']==SHA and s['ordered_case_digest']==EXPECTED_CASES
 assert all(t['file']==m['file'] and float(t['tester_wall_seconds'])<2 for t,m in zip(rows,meta,strict=True))
 assert relative([int(t['score']) for t in rows],basis)==s['own_fixed']
 arms[name]=(rows,s)
numbers={k:[int(r['score']) for r in pair[0]] for k,pair in arms.items()}
common=list(map(max,zip(basis,*numbers.values(),strict=True)))
comp={k:relative(row,common) for k,row in matrix.items()}
best=max(comp,key=comp.get)
alt=lambda row:sum(q+(2*r>=b) for x,b in zip(row,common,strict=True) if x>0 for q,r in [divmod(10**9*x,b)])
assert alt(matrix[best])==comp[best]
res=dict(cases=CASE_COUNT,entrants=len(matrix),historical_winner=[WINNER,WINNER_SCORE],common_winner=[best,comp[best]],
 winner_common=comp[WINNER],changed_maxima=sum(b!=c for b,c in zip(basis,common,strict=True)),hashes=SHA,arms={},paired={})
for k,(rows,s) in arms.items():
 vals=numbers[k]; z=relative(vals,common)
 assert z==alt(vals)
 res['arms'][k]=dict(fixed=s['own_fixed'],common=z,rank=1+sum(t>z for t in comp.values()),absolute=sum(vals),
    wall_max=s['local_max_wall'],wall_median=s['local_median_wall'],max_updates=s['new_case_maxima'],
    source=s['source_sha256_frozen'],binary=s['binary_sha256'],gap=comp[best]-z)
 for k0,v0 in numbers.items():
  dif=[a-b for a,b in zip(vals,v0,strict=True)]
  res['paired'][k+'_vs_'+k0]=dict(wtl=[sum(x>0 for x in dif),dif.count(0),sum(x<0 for x in dif)],
      best_gain=max(dif),worst_loss=min(dif),delete_one_positive=sum(dif)-max(dif))
a.out.mkdir(parents=True,exist_ok=True)
with (a.out/'cases.csv').open('w') as f:
 fields=list(meta[0])+['historical_max','common_max','winner_score']+[f'{k}_{x}' for k in arms for x in ('score','path','actions','redraws','tester_wall_seconds')]
 w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');w.writeheader()
 for i,m in enumerate(meta):
  row=dict(m,historical_max=basis[i],common_max=common[i],winner_score=matrix[WINNER][i])
  for k,(rows,_) in arms.items():
   for x in ('score','path','actions','redraws','tester_wall_seconds'):row[f'{k}_{x}']=rows[i][x]
  w.writerow(row)
(a.out/'summary.json').write_text(json.dumps(res,indent=2)+'\n')
print(json.dumps({k:v for k,v in res.items() if k!='paired'},indent=2))
