#!/usr/bin/env python3
import argparse,csv,hashlib,json,statistics
from pathlib import Path
H={
 "seeds":"45933552af3c557ff53d4e1397ef9fe10cedea89f10fe8140ceb489569dacea2",
 "inputs":"57f4e664d458d14dc1feab9f24f5fc43e522eab3dab763066f5d47b8be075752",
 "scores":"2ba001dcd7955e7f3607e9eb5e53737dbfa5d61e3e35d34c984ed9e4ba01f252",
 "ranks":"a85d5353c64a1b930d424129e74b0d577e3962a11ffbdeda57a5d4eea8ff7b38",
 "all_cases":"f834e7ca41ecd1b0b2a1c8a2731361bf261c51f69605d9f58832a1edbc391351",
}
N=3000;ENT=1132;WIN="terry_u16";TOP=2140937483257; K=10**9
def sha(x):return hashlib.sha256(x).hexdigest()
def rel(v,b):
 return (2*K*b+v)//(2*v) if v>0 else 0
def div(v,b):
 if v<=0:return 0
 a,c=divmod(K*b,v);return a+(2*c>=v)
def score(xs,bs):return sum(rel(x,b) for x,b in zip(xs,bs,strict=True))
p=argparse.ArgumentParser()
for k in ('archive','inputs','base','out'):p.add_argument(k,type=Path)
p.add_argument('--new',type=Path);a=p.parse_args()
for k,v in H.items():
 if k!='all_cases':assert sha((a.archive/k).read_bytes())==v,k
data=list(csv.DictReader((a.archive/'inputs').open()))
seeds=(a.archive/'seeds').read_text().splitlines()
assert len(seeds)==len(set(seeds))==len(data)==N
assert [x['seed'] for x in data]==seeds and [x['file'] for x in data]==[f'{i:04d}' for i in range(N)]
r=json.loads((a.archive/'ranks').read_text());assert [q['UserScreenName'] for q in r if q['Place']==1]==[WIN]
hist={}
with (a.archive/'scores').open() as f:
 r=csv.reader(f);assert next(r)[:2]==['min',str(K)]
 for k,*v in r:
  assert k not in hist and len(v)==N
  hist[k]=list(map(int,v))
assert len(hist)==ENT
b=[min(v for v in col if v>0) for col in zip(*hist.values(),strict=True)]
h={k:score(v,b) for k,v in hist.items()}
assert max(h,key=h.get)==WIN and h[WIN]==TOP
rows={k:{} for k in ('prior_control','prior','candidate')}
hist_fields=('score','seconds','cost','drills','surveys','guesses','wrong','ops','action_sha256')
for f in sorted(a.base.glob('cases-*.csv')):
 for r in csv.DictReader(f.open()):
  for a0,a1 in (('prior_control','control'),('prior','candidate')):
   q=rows[a0];assert r['file'] not in q
   q[r['file']]=dict(r, data_sha256=r['input_sha256'],solved='1',**{k:r[f'{a1}_{k}']for k in hist_fields})
for f in sorted(a.new.glob('full-*.csv')):
 for r in csv.DictReader(f.open()):
  assert r['arm']=='revisit' and r['file'] not in rows['candidate']
  rows['candidate'][r['file']]=r
assert all(len(v)==N for v in rows.values())
raw={k:[int(v[u['file']]['score']) for u in data] for k,v in rows.items()}
original_common=[min(v) for v in zip(b,raw['prior_control'],raw['prior'],strict=True)]
assert sum(raw['prior'])==159_556_852_013 and score(raw['prior'],original_common)==686_012_826_122
assert score(hist[WIN],original_common)==2_140_787_627_196
joint=[min(v) for v in zip(b,*raw.values(),strict=True)]
rh={k:score(v,joint) for k,v in hist.items()}
trueleader=max(rh,key=rh.get)
assert sum(div(i,j) for i,j in zip(hist[trueleader],joint,strict=True))==rh[trueleader]
d=hashlib.sha256();v=[]
for i,u in enumerate(data):
 file=u['file'];x=(a.inputs/(file+'.txt')).read_bytes();d.update(x); hx=sha(x)
 ps=x.splitlines()
 assert [float(n) for n in ps[0].split()]==[float(u[k]) for k in ('N','M','eps')]
 assert sum(int(q.split()[0]) for q in ps[1:1+int(u['M'])])==int(u['total'])
 row=dict(u,input_sha256=hx,archive_min=b[i],common_min=joint[i],terry_abs=hist[WIN][i])
 for k,r in rows.items():
  z=r[file]
  assert z['seed']==u['seed'] and z['data_sha256']==hx and z['solved']=='1' and float(z['seconds'])<3
  row.update({f'{k}_{a}':z[a] for a in ('score','seconds','cost','drills','surveys','guesses','wrong','ops','action_sha256')})
 v.append(row)
assert d.hexdigest()==H['all_cases']
j=dict(cases=N,entrants=ENT,archive_winner=[WIN,TOP],joint_winner=[trueleader,rh[trueleader]],
 history_winner_on_joint=rh[WIN],changed_minima=sum(x!=y for x,y in zip(b,joint,strict=True)),source_hashes=H,arms={},slices={})
main="prior"
for k,r in rows.items():
 x=raw[k];p=score(x,joint)
 assert p==sum(div(i,j) for i,j in zip(x,joint,strict=True))
 solo=[min(i,j) for i,j in zip(b,x,strict=True)]
 m=dict(absolute=sum(x),fixed=score(x,b),common=p,solo=score(x,solo),terry_solo=score(hist[WIN],solo),
        rank=1+sum(y>p for y in rh.values()),ties=sum(y==p for y in rh.values()),
        max_time=max(float(z['seconds']) for z in r.values()),
        median_time=statistics.median(float(z['seconds']) for z in r.values()),max_operations=max(int(z['ops']) for z in r.values()),
        wtl=[sum(i<l for i,l in zip(x,raw[main],strict=True)),sum(i==l for i,l in zip(x,raw[main],strict=True)),sum(i>l for i,l in zip(x,raw[main],strict=True))],
        changed_minima_solo=sum(i!=l for i,l in zip(b,solo,strict=True)))
 for n in ('drills','surveys','guesses','wrong','ops'):m[n]=sum(int(z[n]) for z in r.values())
 j['arms'][k]=m
for tag,ok in [('M2',lambda m,e:m==2),('M3',lambda m,e:m==3),('M4plus',lambda m,e:m>=4),('eps<=.08',lambda m,e:e<=.08),('eps>.15',lambda m,e:e>.15)]:
 aa=[i for i,u in enumerate(data) if ok(int(u['M']),float(u['eps']))]
 j['slices'][tag]={k:dict(n=len(aa),absolute=sum(x[i] for i in aa),fixed=sum(rel(x[i],b[i]) for i in aa),common=sum(rel(x[i],joint[i]) for i in aa)) for k,x in raw.items()}
a.out.mkdir(parents=True,exist_ok=True)
for i in range(0,N,150):
 with (a.out/f'cases-{i:04d}.csv').open('w') as f:
  wr=csv.DictWriter(f,fieldnames=list(v[0]),lineterminator='\n');wr.writeheader();wr.writerows(v[i:i+150])
(a.out/'summary.json').write_text(json.dumps(j,indent=2)+'\n')
print(json.dumps({k:v for k,v in j.items() if k not in ('slices','source_hashes')},indent=2))
