#!/usr/bin/env python3
"""Recompute every AHC066 historical participant on the same case minima."""
import argparse,csv,json,hashlib,statistics
from pathlib import Path
P=1268
N=2000
K=1_000_000_000
SHA=dict(seeds='d88ec61a00aa2dfb0be89801a7320e56550cf9c71cc2e6959f79c5eb057cf9ae',
         inputs='50bfe8fa4be3e043f924c9bb6797fa78db9d0fc28c4db3f5a270934d77ecf7d1',
         scores='edde18d960f3f47b2fad0ffa8e539274ce2d18797b73dca7d30c49d179866a82',
         ranks='941c97122d5a9cb6d06e016c97983bb77e24bd54160a771e3664556ca3a11ad1')
def sha(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def score(n,d):
 return (2*K*n+d)//(2*d) if d>0 else 0
def alternative(n,d):
 if d<=0:return 0
 f,r=divmod(K*n,d)
 return f+(2*r>=d)
def sums(q,b):return sum(score(m,c) for m,c in zip(b,q,strict=True))
def main():
 z=argparse.ArgumentParser()
 for k in ('official','cases','prior','runs','out','new'):z.add_argument(k,type=Path)
 a=z.parse_args()
 for k,s in SHA.items():assert sha(a.official/k)==s,k
 m=list(csv.DictReader((a.official/'inputs').open()))
 rng=(a.official/'seeds').read_text().split()
 assert len(m)==len(rng)==len(set(rng))==N
 assert [r['seed'] for r in m]==rng and [r['file'] for r in m]==[f'{i:04d}' for i in range(N)]
 old=[]
 for f in sorted(a.prior.glob('official_*.csv')):old.extend(csv.DictReader(f.open()))
 assert len(old)==N
 hs={}
 with (a.official/'scores').open() as f:
  p=csv.reader(f)
  assert next(p)[:2]==['min',str(K)]
  for label,*vals in p:
   assert label not in hs and len(vals)==N
   hs[label]=list(map(int,vals));assert all(v!=0 for v in hs[label])
 assert len(hs)==P
 mins=[min(v for v in row if v>0) for row in zip(*hs.values(),strict=True)]
 archived={k:sums(v,mins) for k,v in hs.items()}
 official=json.loads((a.official/'ranks').read_text())
 leader=lambda t:max(t,key=t.get)
 assert leader(archived)=='kurakura' and archived['kurakura']==1_893_330_847_366
 assert [x['UserScreenName'] for x in official if x['Place']==1]==['kurakura']
 sh={}
 for f in sorted(a.runs.glob('full-*.csv'))+sorted(a.new.glob('new-*.csv')):
  for v in csv.DictReader(f.open()):
   key=(v['arm'],int(v['case']));assert key not in sh
   sh[key]=v
 assert len(sh)==N*3 and {k for k,_ in sh}=={'control','candidate','revisit'}
 batch=hashlib.sha256()
 for i,(x,r) in enumerate(zip(old,m,strict=True)):
  p=(a.cases/(r['file']+'.txt')).read_bytes();h=hashlib.sha256(p).hexdigest();batch.update(p)
  assert r['file']==x['file'] and r['seed']==x['seed'] and x['input_sha']==h
  assert p.splitlines()[0].decode().split()==[r[k] for k in ('N','M','T')]
  for f in ('control','candidate','revisit'):
   v=sh[f,i]
   assert r['seed']==v['seed'] and v['input_sha']==h
   assert len(v['output_sha'])==64 and 0<float(v['elapsed_ms'])<1930
   assert all(r[k]==v[k] for k in ('N','M','T')) and v['completed']==r['M']
   assert int(v['expanded'])<=int(r['T']) and 0<int(v['cost'])<=int(r['T'])
 assert batch.hexdigest()=='3b842db6421d26ca34f04ad2f906d793302be8beed08e900a737352bd8cac5ae'
 arm=['incumbent510','control','candidate','revisit']
 ls={arm[0]:[int(v['new_raw']) for v in old]}
 for k in arm[1:]:ls[k]=[int(sh[k,i]['cost']) for i in range(N)]
 assert sum(ls[arm[0]])==454161 and sums(ls[arm[0]],mins)==1521512539884
 assert sums(ls['candidate'],mins)==1576088147563 and sums(ls['control'],mins)==1575009666572
 combined=[min(v) for v in zip(mins,*ls.values(),strict=True)]
 results={k:sums(v,combined) for k,v in hs.items()}
 assert all(results[k]==sum(alternative(m,c) for m,c in zip(combined,hs[k],strict=True)) for k in {leader(results),'kurakura'})
 wtl=lambda x,y:[sum(a<b for a,b in zip(x,y)),sum(a==b for a,b in zip(x,y)),sum(a>b for a,b in zip(x,y))]
 summary=dict(cases=N,historical=P,archived_winner=['kurakura',archived['kurakura']],
              winning_new_basis=[leader(results),max(results.values())],kurakura_shared=results['kurakura'],
              changed_minima=sum(n!=a for n,a in zip(combined,mins)),arms={})
 for k in arm:
  a0=ls[k];s=sums(a0,combined)
  assert s==sum(alternative(v,c) for v,c in zip(combined,a0,strict=True))
  solomin=[min(m,x) for m,x in zip(mins,a0,strict=True)]
  tm=[float(v['new_elapsed_ms']) for v in old] if k==arm[0] else [float(sh[k,i]['elapsed_ms']) for i in range(N)]
  reg=None if k==arm[0] else [
    sum(int(sh[k,i]['first_reg_key'])==0 for i in range(N)),
    sum(int(sh[k,i]['first_reg_key'])>0 and int(sh[k,i]['pickup_before_reg'])==0 for i in range(N)),
    sum(int(sh[k,i]['pickup_before_reg'])>0 for i in range(N))]
  summary['arms'][k]=dict(raw=sum(a0), relative_fixed=sums(a0,mins),relative_common=s,
    reference_rank=1+sum(q>s for q in results.values()),ties=sum(q==s for q in results.values()),
    versus_old=wtl(a0,ls[arm[0]]),versus_control=wtl(a0,ls['control']),versus_previous=wtl(a0,ls['candidate']),max_ms=max(tm),
    median_ms=statistics.median(tm),solo=sums(a0,solomin),kurakura_solo=sums(hs['kurakura'],solomin),
    solo_min_updates=sum(o!=n for o,n in zip(solomin,mins)),reg_positions=reg,
    versus_kurakura=wtl(a0,hs['kurakura']))
 a.out.mkdir(parents=True,exist_ok=True)
 for st in range(0,N,125):
  with (a.out/f'case-{st:04d}.csv').open('w') as f:
   columns='case seed N M T W input_sha prior_510 prior_exp prior_elapsed prior_own_sha archived_best common_best kurakura'.split()
   fields='cost expanded elapsed_ms first_reg_key start_site pickup_before_reg graphs beams word output_sha'.split()
   columns += [f'{k}_{x}' for k in arm[1:] for x in fields]
   w=csv.DictWriter(f,fieldnames=columns,lineterminator='\n');w.writeheader()
   for i in range(st,min(st+125,N)):
    rr=m[i]; zz={k:rr[k] for k in ('seed','N','M','T','W')}
    zz.update(case=rr['file'],input_sha=old[i]['input_sha'],prior_510=ls[arm[0]][i],
        prior_exp=old[i]['new_expanded'],prior_elapsed=old[i]['new_elapsed_ms'],prior_own_sha=old[i]['new_output_sha'],
        archived_best=mins[i],common_best=combined[i],kurakura=hs['kurakura'][i])
    for k in arm[1:]:zz.update({f'{k}_{f}':sh[k,i][f] for f in fields})
    w.writerow(zz)
 (a.out/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
 print(json.dumps(summary,indent=2))
if __name__=='__main__':main()

