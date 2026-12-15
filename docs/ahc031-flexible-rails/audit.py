#!/usr/bin/env python3
"""AHC031 rank replay from the authentic case matrix and matched source hashes."""
import argparse,csv,hashlib,json,statistics
from pathlib import Path
N=2000;P=1059;K=10**9;TOP=1722250219489; WIN='saharan'
H={
 'seeds':'16f021f46aad43a81ad05ebf38ed2b6ac813eafacbb6ad98549832218314db8f',
 'inputs':'3baf0d558ce8012f62e82495275f2fd451a8a46ea30cd12e2d82752712c0a40b',
 'scores':'3bc6bdaf8e6e259a4b80a5e45cfde40ff63349ce7a72cbba07cca24f88245fea',
 'ranks':'a37ab848f6569d6437f27880d9da3d34a0afebbe86132627656388bab66d1f44',
 'inputs_ordered':'fa86ae8d02867f4bdb27e5183ede4d976ebdf9892218b97f811d56a93c7d82f3',
}
def sha(x):return hashlib.sha256(x).hexdigest()
def rel(x,b):
 return (2*K*b+x)//(2*x) if x>0 else 0
def check(x,b):
 if x<=0:return 0
 q,r=divmod(K*b,x);return q+(2*r>=x)
def total(a,b):return sum(rel(x,y) for x,y in zip(a,b,strict=True))
p=argparse.ArgumentParser()
for name in ('archive','cases','baseline','out'):p.add_argument(name,type=Path)
p.add_argument('--new',type=Path);a=p.parse_args()
for k,v in H.items():
 if k!='inputs_ordered':assert sha((a.archive/k).read_bytes())==v,k
meta=list(csv.DictReader((a.archive/'inputs').open()))
seed=(a.archive/'seeds').read_text().splitlines()
assert len(seed)==len(set(seed))==len(meta)==N
assert [r['seed'] for r in meta]==seed and [r['file'] for r in meta]==[f'{i:04d}' for i in range(N)]
h={}
with (a.archive/'scores').open() as f:
 r=csv.reader(f);assert next(r)[:2]==['min',str(K)]
 for k,*v in r:
  assert k not in h and len(v)==N
  h[k]=list(map(int,v))
assert len(h)==P
b=[min(x for x in z if x>0) for z in zip(*h.values(),strict=True)]
orig={k:total(v,b) for k,v in h.items()}
assert max(orig,key=orig.get)==WIN and orig[WIN]==TOP
q=json.loads((a.archive/'ranks').read_text());assert [x['UserScreenName'] for x in q if x['Place']==1]==[WIN]
arms={}
for path in (a.baseline,a.new):
 if path is None:continue
 full=sorted(path.glob('full-*.csv'))
 if not full and path==a.baseline:
  for f in sorted(path.glob('case-*.csv')):
   for r in csv.DictReader(f.open()):
    for name in ('incumbent','candidate'):
     col=arms.setdefault(name,{})
     assert r['file'] not in col
     col[r['file']]=dict(r,**{z:r[f'{name}_{z}']for z in ('score','area','h','v','seconds','output_sha256')})
 else:
  for f in full:
   for r in csv.DictReader(f.open()):
    col=arms.setdefault(r['arm'],{})
    assert r['file'] not in col;col[r['file']]=r
assert all(len(v)==N for v in arms.values()) and 'incumbent' in arms
raw={k:[int(x[v['file']]['score']) for v in meta] for k,x in arms.items()}
assert set(arms)=={'incumbent','candidate','revisit'}
assert sum(raw['incumbent'])==434_007_878 and total(raw['incumbent'],b)==319_483_503_114
assert sum(raw['candidate'])==409_244_486 and total(raw['candidate'],b)==356_103_335_894
joint=[min(z) for z in zip(b,*raw.values(),strict=True)]
rank={k:total(v,joint) for k,v in h.items()}
winner=max(rank,key=rank.get)
assert sum(check(i,j) for i,j in zip(h[winner],joint,strict=True))==rank[winner]
digest=hashlib.sha256(); rows=[]; slack=[]
for i,x in enumerate(meta):
 u=x['file'];inp=(a.cases/(u+'.txt')).read_bytes();digest.update(inp);hh=sha(inp)
 w,d,n,*num=map(int,inp.split());e=w*w-sum(num)//d
 assert (d,n,e)==tuple(int(x[k]) for k in ('D','N','E'))
 slack.append(min(w*w-sum(num[t*n:(t+1)*n]) for t in range(d)))
 row=dict(x,input_sha256=hh,archive_min=b[i],joint_min=joint[i],saharan_absolute=h[WIN][i],min_slack=slack[-1])
 for k,r in arms.items():
  v=r[u]
  assert v['seed']==x['seed'] and v['input_sha256']==hh and float(v['seconds'])<3
  assert int(v['score'])==1+sum(int(v[z]) for z in ('area','h','v'))
  row.update({f'{k}_{z}':v[z] for z in ('score','area','h','v','seconds','output_sha256')})
 rows.append(row)
assert digest.hexdigest()==H['inputs_ordered']
result=dict(cases=N,entrants=P,original_winner=[WIN,TOP],joint_winner=[winner,rank[winner]],saharan_common=rank[WIN],
   changed_minima=sum(x!=y for x,y in zip(b,joint,strict=True)),hashes=H,arms={},slices={})
for k,x in raw.items():
 m=arms[k];v=total(x,joint)
 assert sum(check(i,j) for i,j in zip(x,joint,strict=True))==v
 solo=[min(i,j) for i,j in zip(b,x,strict=True)]
 result['arms'][k]=dict(absolute=sum(x),fixed=total(x,b),common=v,rank=1+sum(u>v for u in rank.values()),
   ties=sum(u==v for u in rank.values()),solo=total(x,solo),saharan_solo=total(h[WIN],solo),
   seconds_max=max(float(y['seconds']) for y in m.values()),seconds_median=statistics.median(float(y['seconds']) for y in m.values()),
   case_minima_up=sum(i!=j for i,j in zip(b,solo,strict=True)),
   perfect=sum(u==1 for u in x),zero_shortage=sum(y['area']=='0' for y in m.values()),
   wtl_vs_incumbent=[sum(i<j for i,j in zip(x,raw['incumbent'],strict=True)),sum(i==j for i,j in zip(x,raw['incumbent'],strict=True)),sum(i>j for i,j in zip(x,raw['incumbent'],strict=True))])
 result['arms'][k]['wtl_vs_spine']=[sum((old>new)-(old<new)==f for old,new in zip(raw['candidate'],x,strict=True)) for f in (1,0,-1)]
 result['arms'][k]['wtl_vs_saharan']=[sum((old>new)-(old<new)==f for old,new in zip(h[WIN],x,strict=True)) for f in (1,0,-1)]
 for z in ('area','h','v'):result['arms'][k][z]=sum(int(y[z]) for y in m.values())
for k,good in [('tight',lambda e:e<5000),('middle',lambda e:5000<=e<50000),('ample',lambda e:e>=50000)]:
 sel=[i for i,s in enumerate(slack) if good(s)]
 result['slices'][k]={k:dict(n=len(sel),absolute=sum(v[i] for i in sel),relative=sum(rel(v[i],joint[i]) for i in sel)) for k,v in raw.items()}
a.out.mkdir(parents=True,exist_ok=True)
for i in range(0,N,100):
 with (a.out/f'case-{i:04d}.csv').open('w') as f:
  wr=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');wr.writeheader();wr.writerows(rows[i:i+100])
(a.out/'summary.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps({k:v for k,v in result.items() if k not in ('slices','hashes')},indent=2))
