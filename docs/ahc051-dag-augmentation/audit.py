#!/usr/bin/env python3
"""Reconstruct exact relative totals for the authentic rated AHC051 result."""
import argparse,csv,hashlib,json,statistics
from pathlib import Path
N=2000;P=1183;K=10**9;TOP=1721504233142;WIN='eijirou'
H={
 'seeds':'b61fb5678d480a79e25a50141403e14e8e245d5699e90aa53d4fad893e10dee8',
 'inputs':'1e3708bf9507f664c83dc1c4ac4cb4ec065739eb712be1f1ddce65c0c43e51d8',
 'scores':'7c1b931d4c62deb3fd63d1a3401e398e9ecba0bffdc2d3439d6f58b2bf0ec838',
 'ranks':'e3f3f03db9f7d8c82836012b3e2aec2002f1c200dbab1ba817703d2035091dcc',
 'ordered_cases':'3e445ad76729140d14bb4d3461270bb5c4fdac74e89ecf8a33c08c65bcdd3766',
}
def sha(x):return hashlib.sha256(x).hexdigest()
def rel(z,b):return (2*K*b+z)//(2*z) if z>0 else 0
def check(z,b):
 if z<=0:return 0
 q,r=divmod(K*b,z);return q+(2*r>=z)
def total(a,b):return sum(rel(x,y) for x,y in zip(a,b,strict=True))
p=argparse.ArgumentParser()
for name in ('official','cases','baseline','out'):p.add_argument(name,type=Path)
p.add_argument('--new',type=Path,action='append',default=[]);a=p.parse_args()
for k in ('seeds','inputs','scores','ranks'):assert sha((a.official/k).read_bytes())==H[k],k
meta=list(csv.DictReader((a.official/'inputs').open()))
seeds=(a.official/'seeds').read_text().splitlines()
assert [x['seed'] for x in meta]==seeds and len(meta)==len(set(seeds))==N
assert [x['file'] for x in meta]==[f'{i:04d}' for i in range(N)]
archive={}
with (a.official/'scores').open() as f:
 rows=csv.reader(f)
 assert next(rows)==['min',str(K),'https://img.atcoder.jp/ahc051/jdd9gfQC.html']
 for n,*v in rows:
  assert len(v)==N and n not in archive
  archive[n]=list(map(int,v))
assert len(archive)==P
old_min=[min(x for x in v if x>0) for v in zip(*archive.values(),strict=True)]
historic={k:total(x,old_min) for k,x in archive.items()}
assert max(historic,key=historic.get)==WIN and historic[WIN]==TOP
rank=json.loads((a.official/'ranks').read_text())
assert [x['UserScreenName'] for x in rank if x['Place']==1]==[WIN]
arms={}
for d in (a.baseline,*a.new):
 for f in sorted(d.glob('full-*.csv')):
  for u in csv.DictReader(f.open()):
   z=arms.setdefault(u['arm'],{});assert u['file'] not in z;z[u['file']]=u
assert 'incumbent' in arms and all(len(v)==N for v in arms.values())
costs={k:[int(v[o['file']]['cost']) for o in meta] for k,v in arms.items()}
common=[min(v) for v in zip(old_min,*costs.values(),strict=True)]
official={k:total(v,common) for k,v in archive.items()}
if not any(a!=b for a,b in zip(old_min,common)):
 assert official==historic
w=max(official,key=official.get);assert sum(check(i,j) for i,j in zip(archive[w],common))==official[w]
digest=hashlib.sha256();rows=[]
for i,x in enumerate(meta):
 raw=(a.cases/(x['file']+'.txt')).read_bytes();digest.update(raw);h=sha(raw)
 assert raw.splitlines()[0].decode().split()==[x[k] for k in 'NMK']
 z=dict(x,input_sha256=h,archive_min=old_min[i],common_min=common[i],historic_winner_cost=archive[WIN][i])
 for k,g in arms.items():
  t=g[x['file']];assert t['seed']==x['seed'] and t['input_sha']==h and float(t['wall_s'])<2
  z.update({f'{k}_{field}':t[field] for field in ('cost','reachable','installed','distinct_edges','wall_s','output_sha')})
 rows.append(z)
assert digest.hexdigest()==H['ordered_cases']
result=dict(cases=N,entrants=P,historical_winner=[WIN,TOP],joint_winner=[w,official[w]],eijirou_common=official[WIN],
            changed_minima=sum(a!=b for a,b in zip(old_min,common)),hashes=H,arms={},slices={})
for k,c in costs.items():
 m=arms[k];t=total(c,common);assert sum(check(i,j) for i,j in zip(c,common))==t
 own=[min(i,j) for i,j in zip(c,old_min)]
 old=costs['incumbent']
 result['arms'][k]=dict(absolute=sum(c),fixed=total(c,old_min),common=t,relative_rank=1+sum(z>t for z in official.values()),
   same_total=sum(z==t for z in official.values()),own=total(c,own),leader_own=total(archive[WIN],own),
   wall_max=max(float(z['wall_s']) for z in m.values()),wall_median=statistics.median([float(z['wall_s']) for z in m.values()]),
   changed_minima=sum(i!=j for i,j in zip(own,old_min)),all_processors=sum(z['reachable']==z['N'] for z in m.values()),
   installed=sum(int(z['installed']) for z in m.values()),distinct_edges=sum(int(z['distinct_edges']) for z in m.values()),
   wtl=[sum(i<j for i,j in zip(c,old)),sum(i==j for i,j in zip(c,old)),sum(i>j for i,j in zip(c,old))])
if 'candidate' in costs and 'majority' in costs:
 left,right=costs['candidate'],costs['majority']
 delta=[b-a for a,b in zip(left,right,strict=True)]
 result['majority_vs_bridge']=dict(wtl=[sum(d<0 for d in delta),sum(d==0 for d in delta),sum(d>0 for d in delta)],
   worst_delta=max(delta),best_delta=min(delta),gap_to_winner=official[w]-result['arms']['majority']['common'],
   absolute_delta=sum(delta))
for label,g in [('small',lambda d:d<=10),('medium',lambda d:11<=d<=15),('large',lambda d:d>=16)]:
 ids=[i for i,z in enumerate(meta) if g(int(z['N']))]
 result['slices'][label]={k:dict(n=len(ids),absolute=sum(v[i] for i in ids),relative=sum(rel(v[i],common[i]) for i in ids)) for k,v in costs.items()}
a.out.mkdir(parents=True,exist_ok=True)
for i in range(0,N,100):
 with (a.out/f'case-{i:04d}.csv').open('w') as f:
  w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows[i:i+100])
(a.out/'summary.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps({k:v for k,v in result.items() if k not in ('hashes','slices')},indent=2))
