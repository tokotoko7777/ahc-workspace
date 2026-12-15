#!/usr/bin/env python3
"""Compare the original AHC063 ranks with exactly the same seeds, labels and rounding."""
import argparse, csv, json, math, statistics, hashlib
from array import array
from bisect import bisect_left, bisect_right
from collections import Counter
from pathlib import Path
from audit_official import N,P,SCALE,FIRST,HASHES,points,add_column
a=argparse.ArgumentParser()
for k in ('official','prior','records','out'):a.add_argument(k,type=Path)
r=a.parse_args()
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def parts(d,prefix):return [v for f in sorted(d.glob(prefix)) for v in csv.DictReader(f.open())]
for k,s in HASHES.items():assert sha(r.official/k)==s
assert sha(r.official/'rank')=='9bb82987225e029b385ea6f07d662b9b07689ce3ff75ea9f36d7568ba6e1de52'
meta=list(csv.DictReader((r.official/'metadata').open()))
seeds=(r.official/'seeds').read_text().splitlines()
assert len(meta)==len(seeds)==len(set(seeds))==N and seeds==[x['seed'] for x in meta]
prior=parts(r.prior,'official-*.csv')
assert len(prior)==N
hist={}
with (r.official/'historical').open() as f:
 rd=csv.reader(f);assert next(rd)[:2]==['rank_min',str(SCALE)]
 for label,*a in rd:
  assert len(a)==N and label not in hist
  hist[label]=array('i',map(int,a))
assert len(hist)==P
labels=list(hist);rhoo=labels.index('rhoo')
cols=[sorted((v,i) for i,v in enumerate(a) if v>=0) for a in zip(*hist.values())]
old='incumbent850'; candidates=[old]; logs={old:[]}
for i,(m,v) in enumerate(zip(meta,prior,strict=True)):
 assert v['case']==m['file']==f'{i:04d}'
 assert all(v[k]==m[k] for k in ['N','M','C'])
 logs[old].append(dict(cost=int(v['new_cost']),ms=float(v['new_ms']), errors=int(v['new_errors']),missing=int(v['new_missing']),bites=int(v['new_bites']),input_sha=v['input_sha256'],output_sha=''))
q=parts(r.records,'full-*.csv')
rows={}
for v in q:
 k=v['arm'];idx=int(v['case'])
 assert (k,idx) not in rows and 0<=idx<N,k
 assert v['case']==meta[idx]['file'] and all(v[f]==meta[idx][f] for f in ['N','M','C','seed'])
 assert v['input_sha']==prior[idx]['input_sha256']
 assert float(v['ms'])<1960
 rows[k,idx]=dict(cost=int(v['cost']),ms=float(v['ms']),errors=int(v['errors']),missing=int(v['missing']),bites=int(v['bites']),
   input_sha=v['input_sha'],output_sha=v['output_sha'])
new=sorted(set(a for a,i in rows))
assert len(new)>=2 and len(rows)==len(new)*N
for k in new:logs[k]=[rows[k,i] for i in range(N)]
candidates+=new
costs={x:[z['cost'] for z in logs[x]] for x in candidates}
n=P+len(candidates)
archive=[0]*P;merged=[0]*n
number_updated=0
independent_rhoo_fixed=independent_rhoo_common=0
fixed={k:[0]*N for k in candidates};common={k:[0]*N for k in candidates}
solo={k:[0,0] for k in candidates}
def independent(rank2,p):
 v=(2*p-rank2)*SCALE
 q,rr=divmod(v,2*p)
 return q+(rr>=p)
for i,c in enumerate(cols):
 add_column(c,archive,P)
 extended=sorted(c+[(v[i],P+j) for j,v in enumerate(costs.values())])
 number_updated+=extended[0][0]<c[0][0]
 add_column(extended,merged,n)
 histcount=Counter(v for v,_ in c)
 counts=Counter(v for v,_ in extended)
 u_before=0;u_rank={}
 for u,k in sorted(counts.items()):u_rank[u]=2*u_before+k-1;u_before+=k
 hv=hist['rhoo'][i]
 assert hv>=0
 unf=lambda ct:2*sum(v for val,v in ct.items() if val<hv)+ct[hv]-1
 independent_rhoo_fixed+=independent(unf(histcount),P)
 independent_rhoo_common+=independent(unf(counts),n)
 for j,l in enumerate(candidates):
  z=costs[l][i]
  rank2=bisect_left(c,(z,-1))+bisect_right(c,(z,P))
  assert rank2==2*sum(v for val,v in histcount.items() if val<z)+histcount[z]
  x=points(rank2,P);y=points(u_rank[z],n)
  assert x==independent(rank2,P) and y==independent(u_rank[z],n)
  fixed[l][i]=x;common[l][i]=y
  h=hist['rhoo'][i]
  r2=bisect_left(c,(h,-1))+bisect_right(c,(h,P))-1
  solo[l][0]+=points(rank2,P+1)
  solo[l][1]+=points(r2+(2 if z<h else z==h),P+1)
assert all(sum(common[l])==merged[P+i] for i,l in enumerate(candidates))
assert independent_rhoo_fixed==archive[rhoo] and independent_rhoo_common==merged[rhoo]
oldscore=1478566455690
assert sum(fixed[old])==oldscore
top=sorted(zip(labels,archive),key=lambda p:-p[1])
official=json.loads((r.official/'rank').read_text())
order=[x['UserScreenName'] for x in sorted(official,key=lambda x:x['Place'])[:3]]
assert top[0]==FIRST and [x[0] for x in top[:3]]==order
r.out.mkdir(parents=True,exist_ok=True)
for st in range(0,N,125):
 with (r.out/f'case-{st:04d}.csv').open('w') as f:
  fields=['case','seed','N','M','C','input_sha','rhoo_cost']+[f'{k}_{field}' for k in candidates
     for field in ('cost','ms','missing','errors','bites','relative_fixed','relative_common','output_sha')]
  wr=csv.DictWriter(f,fieldnames=fields,lineterminator="\n");wr.writeheader()
  for i in range(st,min(st+125,N)):
   z=meta[i];d={k:z[k] for k in ('seed','N','M','C')}
   d.update(case=z['file'],input_sha=prior[i]['input_sha256'],rhoo_cost=hist['rhoo'][i])
   for k in candidates:
    d.update({f'{k}_{j}':h for j,h in logs[k][i].items() if j!='input_sha'})
    d[f'{k}_relative_fixed']=fixed[k][i];d[f'{k}_relative_common']=common[k][i]
   wr.writerow(d)
def arm(k,I):
 b=[logs[k][i] for i in I];cost=[e['cost'] for e in b]
 diff=[logs[old][i]['cost']-logs[k][i]['cost'] for i in I]
 return dict(cases=len(I), raw=sum(cost), missing=sum(e['missing'] for e in b),errors=sum(e['errors'] for e in b),
      perfect=sum(0==e['missing']==e['errors'] for e in b),wall_median=statistics.median(e['ms'] for e in b),
      wall_max=max(e['ms'] for e in b),versus_incumbent=[sum(d>0 for d in diff),diff.count(0),sum(d<0 for d in diff)],
      fixed=sum(fixed[k][i] for i in I),common=sum(common[k][i] for i in I))
summary=dict(cases=N,historical_users=P,common_users=n,history_top3=top[:3],common_history_top3=sorted(zip(labels,merged),key=lambda p:-p[1])[:3],
             update_case_minimums=number_updated,arms={k:arm(k,list(range(N))) for k in candidates})
for j,k in enumerate(candidates):
 x=summary['arms'][k]
 x.update(fixed_rank=1+sum(y>x['fixed'] for y in archive),common_rank=1+sum(y>x['common'] for y in merged[:P]),solo_score=solo[k][0],solo_rhoo=solo[k][1])
 if k!=old and 'control' in candidates:
  diff=[a-b for a,b in zip(costs['control'],costs[k],strict=True)]
  x['versus_control']=[sum(d>0 for d in diff),diff.count(0),sum(d<0 for d in diff)]
summary['density']={}
getd=lambda r:float(r['M'])/(int(r['N'])**2)
for label,u,v in [('sparse',0,.4),('medium',.4,.6),('dense',.6,.75+1e-8)]:
 ix=[i for i,q in enumerate(meta) if u<=getd(q)<v]
 summary['density'][label]={k:arm(k,ix) for k in candidates}
(r.out/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
print(json.dumps({k:v for k,v in summary.items() if k!='density'},indent=2))

