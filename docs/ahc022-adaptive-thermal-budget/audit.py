#!/usr/bin/env python3
import argparse,csv,hashlib,json,statistics,collections
from pathlib import Path
H={
 "seeds":"2154215b63e063812cf2bb0ee2370c5193ae4682a3f7ce260e82a52a07663206",
 "inputs":"144726d1aed0310736ffcdc74be1ebddc0e712e45bba355d861bb728f6e095cd",
 "scores":"5864a1b7c0699e66db295ed12611c53567e944f5bbd8965621ac8648b34e2cf1",
 "ranks":"96ec991d8cbedda00a0f71024f6244081e8a61c1aba019de2304e96964d62192",
}
N=3000; SCALE=10**9; TOP='Jirotech'; TS=2808216532758
def digest(a):return hashlib.sha256(a).hexdigest()
def rel(x,y):
 assert y>0
 if x<=0:return 0
 return (2*SCALE*x+y)//(2*y)
def safe(x,y):
 if x<=0:return 0
 a,b=divmod(SCALE*x,y)
 return a+(2*b>=y)
def total(a,b):return sum(rel(x,y) for x,y in zip(a,b,strict=True))
def load_rows(*dirs):
 result={}
 for folder in dirs:
  if folder is None:continue
  for f in sorted(folder.glob('full-*.csv')):
   for x in csv.DictReader(f.open()):
    q=result.setdefault(x['arm'],{})
    assert x['file'] not in q
    q[x['file']]=x
 assert result and all(len(v)==N for v in result.values())
 return result
p=argparse.ArgumentParser()
for name in ('archive','cases','old','out'):p.add_argument(name,type=Path)
p.add_argument('--run',type=Path);p.add_argument('--extra',type=Path);a=p.parse_args()
m=list(csv.DictReader((a.archive/'inputs').open()))
seed=(a.archive/'seeds').read_text().splitlines()
assert len(m)==len(set(seed))==N and [x['seed'] for x in m]==seed
assert [x['file'] for x in m]==[f'{i:04d}' for i in range(N)]
for key,s in H.items():assert digest((a.archive/key).read_bytes())==s,key
data={}
with (a.archive/'scores').open() as f:
 r=csv.reader(f);assert next(r)==['max','','https://img.atcoder.jp/ahc022/u4u4grds7n.html']
 for name,*v in r:
  assert name not in data and len(v)==N
  data[name]=list(map(int,v))
assert len(data)==1063
r=json.loads((a.archive/'ranks').read_text())
if isinstance(r,dict):r=r['standings']
assert [x['UserScreenName'] for x in r if x['Place']==1]==[TOP]
fix=[max(z) for z in zip(*data.values(),strict=True)]
assert min(fix)>0
rank_orig={k:total(v,fix) for k,v in data.items()}
assert max(rank_orig,key=rank_orig.get)==TOP and rank_orig[TOP]==TS
got=load_rows(a.old,a.run,a.extra)
assert 'incumbent' in got or 'control' in got
raw={k:[int(v[u['file']]['absolute']) for u in m] for k,v in got.items()}
joint=[max(z) for z in zip(fix,*raw.values(),strict=True)]
rank_all={k:total(v,joint) for k,v in data.items()}
exact_dense=None
if 'dense' in got:
 assert 'candidate' in got
 exact_dense=sum(q['stdout_sha256']==got['candidate'][i]['stdout_sha256'] for i,q in got['dense'].items())
leader=max(rank_all,key=rank_all.get)
assert sum(safe(i,j) for i,j in zip(data[leader],joint,strict=True))==rank_all[leader]
result=dict(cases=N,historical_count=len(data),archived_winner=[TOP,TS],updated_winner=[leader,rank_all[leader]],
 changed_maxima=sum(i!=j for i,j in zip(fix,joint,strict=True)),input_sha256='a7de90d18b5cb76627acdb032a038d37d29713726a0017d01bae03b3f5f150a9',
 sha256=H,arms={},slices={},dense_exact_output_match=exact_dense)
a.out.mkdir(parents=True,exist_ok=True)
d=hashlib.sha256()
extra=('absolute','wrong','placement','measure_cost','queries','seconds','live_seconds','board_sha256','trace_sha256','stdout_sha256')
for j in range(0,N,150):
 with (a.out/f'cases-{j:04d}.csv').open('w') as f:
  w=csv.DictWriter(f,fieldnames=['file','seed','L','N','S','input_sha256','historical_max','combined_max','Jirotech_absolute']+[f'{k}_{t}' for k in got for t in extra],lineterminator='\n')
  w.writeheader()
  for i in range(j,j+150):
   x=m[i];u=x['file'];b=(a.cases/(u+'.txt')).read_bytes();d.update(b);h=digest(b)
   assert list(map(int,b.splitlines()[0].split()))==[int(x[k]) for k in ('L','N','S')]
   row=dict(x,input_sha256=h,historical_max=fix[i],combined_max=joint[i],Jirotech_absolute=data[TOP][i])
   for k,l in got.items():
    y=l[u]
    assert tuple(y[z] for z in x)==tuple(x.values()) and y['input_sha256']==h
    assert 0<=int(y['queries'])<=10000 and float(y['seconds'])<4
    row.update({f'{k}_{t}':y[t] for t in extra})
   if 'candidate' in got and 'control' in got:
    c=got['candidate'][u]; o=got['control'][u]
    assert int(c['placement'])<=int(o['placement'])
    if int(x['S'])<100:
     assert c['board_sha256']==o['board_sha256']
   if 'control' in got and 'incumbent' in got:
    assert got['control'][u]['board_sha256']==got['incumbent'][u]['board_sha256']

   w.writerow(row)
assert d.hexdigest()==result['input_sha256']
bench='control' if 'control' in got else 'incumbent'
for k,v in raw.items():
 b=got[k];s=total(v,joint)
 assert sum(safe(i,j) for i,j in zip(v,joint,strict=True))==s
 own=[max(i,j) for i,j in zip(v,fix,strict=True)]
 z=result['arms'][k]=dict(absolute=sum(v),fixed=total(v,fix),common=s,alone=total(v,own),
 wins_ties_losses=[sum(i>j for i,j in zip(v,raw[bench],strict=True)),sum(i==j for i,j in zip(v,raw[bench],strict=True)),sum(i<j for i,j in zip(v,raw[bench],strict=True))],
 rank=1+sum(t>s for t in rank_all.values()),ties=sum(t==s for t in rank_all.values()),
 wrong=sum(int(t['wrong']) for t in b.values()),wrong_cases=sum(int(t['wrong'])>0 for t in b.values()),
 seconds_max=max(float(t['seconds']) for t in b.values()),
 seconds_median=statistics.median(float(t['seconds']) for t in b.values()),
 queries_max=max(int(t['queries']) for t in b.values()),top_alone=total(data[TOP],own))
 for x in ('placement','measure_cost','queries'):
  z[x]=sum(int(t[x]) for t in b.values())
for lo,hi in [(1,1),(1,49),(64,225),(256,900),(625,900)]:
 ii=[i for i,r in enumerate(m) if lo<=int(r['S'])<=hi]
 result['slices'][f'{lo}-{hi}']={k:dict(n=len(ii),absolute=sum(v[i] for i in ii),relative=sum(rel(v[i],joint[i]) for i in ii),
 queries=sum(int(got[k][m[i]['file']]['queries']) for i in ii),errors=sum(int(got[k][m[i]['file']]['wrong']) for i in ii)) for k,v in raw.items()}
(a.out/'summary.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps({k:v for k,v in result.items() if k not in ('sha256','slices')},indent=2))
