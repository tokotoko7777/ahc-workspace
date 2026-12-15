#!/usr/bin/env python3
"""AHC072 exact scoring and newest arms on the original cases."""
import argparse,csv,hashlib,json,statistics
from pathlib import Path
N,P=2000,1056
K=10**9
WIN="mech_39"
RANK=1995670086683
HASH={
 "seeds":"67cf8463e118af25951c5e583a5b41607e58143174ac6aa6ca8477285fa70323",
 "inputs":"ddba4faf734b71fe1b58bc35696fdeb51af863ff7bf0938406f972d63bc25770",
 "scores":"a67a32d6e01197c53bee4b616c21c77f978c03005b1071ec03bf10bff1705a6d",
 "ranks":"68c0e375de5410f6a8e71b826c0007fa12da06eed85f8f58e3a7f77d1459f113"}
def sha(p):
 with p.open("rb") as f:return hashlib.file_digest(f,'sha256').hexdigest()
def rel(d,n):
 return (2*K*n+d)//(2*d) if d>0 else 0
def alternative(d,n):
 if d<=0:return 0
 q,r=divmod(K*n,d);return q+(2*r>=d)
def score(a,b):return sum(rel(d,n) for d,n in zip(a,b,strict=True))
def cmp(a,b):return [sum(x<y for x,y in zip(a,b)),sum(x==y for x,y in zip(a,b)),sum(x>y for x,y in zip(a,b))]
def main():
 ap=argparse.ArgumentParser()
 for n in ('archive','inputs','past','run','result'):ap.add_argument(n,type=Path)
 a=ap.parse_args()
 for k,hh in HASH.items():assert sha(a.archive/k)==hh,k
 m=list(csv.DictReader((a.archive/'inputs').open()))
 seeds=(a.archive/'seeds').read_text().splitlines()
 assert len(m)==len(seeds)==len(set(seeds))==N
 assert [x['seed'] for x in m]==seeds and [x['file'] for x in m]==[f'{i:04d}' for i in range(N)]
 p=[]
 for f in sorted(a.past.glob('case-*.csv')):p.extend(csv.DictReader(f.open()))
 assert len(p)==N
 h={}
 with (a.archive/'scores').open() as f:
  r=csv.reader(f)
  assert next(r)[:2]==['min',str(K)]
  for u,*v in r:
   assert u not in h and len(v)==N
   h[u]=list(map(int,v))
 assert len(h)==P
 base=[min(v for v in col if v>0) for col in zip(*h.values(),strict=True)]
 rk={k:score(v,base) for k,v in h.items()}
 assert max(rk,key=rk.get)==WIN and rk[WIN]==RANK
 g=json.loads((a.archive/'ranks').read_text())
 assert [u['UserScreenName'] for u in g if u['Place']==1]==[WIN]
 t={}
 for f in sorted(a.run.glob('full-*.csv')):
  for q in csv.DictReader(f.open()):
   key=q['arm'],int(q['file'])
   assert key not in t;t[key]=q
 assert len(t)==2*N and {k for k,i in t}=={'control','candidate'}
 digest=hashlib.sha256()
 for idx,(q,v) in enumerate(zip(m,p,strict=True)):
  raw=(a.inputs/(q['file']+'.txt')).read_bytes();digest.update(raw)
  hh=hashlib.sha256(raw).hexdigest()
  assert v['input_sha']==hh and v['file']==q['file'] and v['seed']==q['seed']
  ff=raw.splitlines();n,k=map(int,ff[0].split())
  assert (n,k)==tuple(int(q[a]) for a in ('N','K'))
  assert n==len(ff)-1 and sum(x.count(b'#') for x in ff[1:])==int(q['walls'])
  assert sum(97<=t0<97+k for z in ff[1:] for t0 in z)==int(q['M'])
  for label in ('control','candidate'):
   c=t[label,idx]
   assert c['sha_in']==hh and c['seed']==q['seed'] and c['file']==q['file']
   assert int(c['slimes'])==int(q['M']) and float(c['seconds'])<1.70 and len(c['sha_out'])==64
 assert digest.hexdigest()=='1d0602114521dc45e107274127bcf6f6577963616475ba9be879913ab5d4bae8'
 names=('previous','control','candidate')
 actual={'previous':[int(x['candidate_score']) for x in p]}
 for k in names[1:]:actual[k]=[int(t[k,i]['score']) for i in range(N)]
 assert sum(actual['previous'])==686563 and score(actual['previous'],base)==1129052611075
 joint=[min(z) for z in zip(base,*actual.values(),strict=True)]
 shared={u:score(g,joint) for u,g in h.items()}
 top=max(shared,key=shared.get)
 assert shared[top]==sum(alternative(i,j) for i,j in zip(h[top],joint,strict=True))
 result=dict(cases=N,historical_count=P,archived_winner=[WIN,RANK],winner_on_joint=[top,shared[top]],
             shared_mech39=shared[WIN],changed_minima=sum(a!=b for a,b in zip(joint,base,strict=True)),arms={})
 for label in names:
  val=actual[label];s=score(val,joint);solo=[min(x,y) for x,y in zip(val,base,strict=True)]
  assert sum(alternative(m,n) for m,n in zip(val,joint,strict=True))==s
  ts=[float(q['candidate_seconds']) for q in p] if label=='previous' else [float(t[label,i]['seconds']) for i in range(N)]
  z=result['arms'][label]=dict(raw=sum(val),fixed=score(val,base),common=s,solo=score(val,solo),winner_solo=score(h[WIN],solo),
       rank=1+sum(x>s for x in shared.values()),ties=sum(x==s for x in shared.values()),
       max_seconds=max(ts),median_seconds=statistics.median(ts),mean_seconds=statistics.mean(ts),
       versus_previous=cmp(val,actual['previous']),versus_control=cmp(val,actual['control']),versus_winner=cmp(val,h[WIN]),worst_loss_to_control=max(val[i]-actual['control'][i] for i in range(N)))
  if label!='previous':
   for k in ('mixed_flights','split_departure'):
    z[k]=sum(int(t[label,i].get(k) or 0) for i in range(N))
   z['mixed_flight_cases']=sum(int(t[label,i].get('mixed_flights') or 0)>0 for i in range(N))
   z['window_true_split_cases']=sum(int(t[label,i].get('split_departure') or 0)>0 for i in range(N))
 a.result.mkdir(parents=True,exist_ok=True)
 fields='file seed N K M walls input_sha archive_min common_min mech39_abs previous_abs previous_out_sha mech39_common previous_common control_common candidate_common'.split()
 extra='score seconds sha_out mixed_flights split_departure max_height metrics'.split()
 for j in range(0,N,125):
  with (a.result/f'case-{j:04d}.csv').open('w') as f:
   wr=csv.DictWriter(f,fieldnames=fields+[f'{k}_{v}' for k in names[1:] for v in extra],lineterminator='\n');wr.writeheader()
   for i in range(j,min(j+125,N)):
    row=dict(m[i],input_sha=p[i]['input_sha'],archive_min=base[i],common_min=joint[i],mech39_abs=h[WIN][i],
             previous_abs=actual['previous'][i],previous_out_sha=p[i]['candidate_sha_out'],
             mech39_common=rel(h[WIN][i],joint[i]),previous_common=rel(actual['previous'][i],joint[i]),
             control_common=rel(actual['control'][i],joint[i]),candidate_common=rel(actual['candidate'][i],joint[i]))
    row.update({f'{k}_{v}':t[k,i].get(v,'') for k in names[1:] for v in extra})
    wr.writerow(row)
 result['slices']={}
 cuts={'sparse':lambda x:int(x['M'])<45,'dense':lambda x:int(x['M'])>=125,'M90plus':lambda x:int(x['M'])>=90,
       'walled':lambda x:int(x['walls'])/(int(x['N'])**2)>=.30}
 for name,row in cuts.items():
  ix=[i for i,v in enumerate(m) if row(v)]
  result['slices'][name]={k:dict(n=len(ix),raw=sum(val[i] for i in ix),relative=sum(rel(val[i],joint[i]) for i in ix)) for k,val in actual.items()}
 (a.result/'summary.json').write_text(json.dumps(result,indent=2)+'\n')
 print(json.dumps({k:v for k,v in result.items() if k!='slices'},indent=2))
if __name__=='__main__':main()

