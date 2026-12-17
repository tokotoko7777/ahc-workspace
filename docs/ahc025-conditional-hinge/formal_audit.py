#!/usr/bin/env python3
"""Inspect the raw archived score matrix, reconstruct official rank scores and two exact local arms."""
import argparse,csv,json,hashlib,statistics
from collections import Counter
from pathlib import Path
from array import array
N=5000; ENT=1085; K=10**8; WIN='eijirou'; RS=492832027444
KNOWN={
 'seeds':'8a39261299bef0387172c0e0c4523c49b0cb993efd4f702ec7cf5124cf5b4c55',
 'inputs':'f976c335d6768704d98d48ff174bab34fff41a4ab1b72d91d74fd142a07b91ad',
 'scores':'3656f77a7b2c5c59e1e1e78d39eeb5c47d89f830e24d708da2beba914ec1dbeb',
 'ranks':'eb86244b1287b95a65023919a5925cdda3845f0605fd30014651feb9be08c4af',
 'all_cases':'b62d14f9d307992485fc99877aec2444c08b4ebff4e05ecb510940fcd552037e'}
def sha(v):return hashlib.sha256(v).hexdigest()
def points(people,better,tie):
 return (K*(2*people-2*better-tie)+people)//(2*people)
def check_round(n,b,t):
 q,r=divmod(K*(2*n-2*b-t),2*n);return q+(r>=n)
p=argparse.ArgumentParser()
for k in ('archive','cases','old','new','out','freeze','gate'):p.add_argument(k,type=Path)
a=p.parse_args()
freeze=json.loads(a.freeze.read_text()); gate=json.loads(a.gate.read_text())
assert freeze['frozen'] and gate['eligible'] and gate['source_sha256']==freeze['source_sha256']
for k,expect in KNOWN.items():
 if k!='all_cases':assert sha((a.archive/k).read_bytes())==expect,k
meta=list(csv.DictReader((a.archive/'inputs').open()))
seed=(a.archive/'seeds').read_text().splitlines()
assert len(meta)==len(seed)==len(set(seed))==N and [r['seed'] for r in meta]==seed
assert [r['file'] for r in meta]==[f'{i:04}' for i in range(N)]
names=[];hist=[]
with (a.archive/'scores').open() as f:
 r=csv.reader(f);assert next(r)==['rank_min',str(K),'https://img.atcoder.jp/ahc025/tNvZmDfV.html']
 for name,*v in r:
  assert len(v)==N
  names.append(name);hist.append(array('i',map(int,v)))
assert len(names)==len(set(names))==ENT
record=json.loads((a.archive/'ranks').read_text())
assert [q['UserScreenName'] for q in record if q['Place']==1]==[WIN]
winner=names.index(WIN);matrix_peak=max(map(max,hist));assert matrix_peak>ENT and max(hist[winner])>ENT
exp_values=Counter({i:0 for i in names})
by={'incumbent':{},'candidate':{}}
h=hashlib.sha256()
for f in sorted(a.old.glob('cases-*.csv')):
 h.update(f.read_bytes())
 for z in csv.DictReader(f.open()):
  row={key:z[key] for key in ('file','seed','N','D','Q','input_sha256')}
  row.update({key:z['candidate_'+key] for key in ('score','seconds','output_sha256')})
  assert row['file'] not in by['incumbent']
  by['incumbent'][row['file']]=row
ver=json.loads((a.new.parent/'verified.json').read_bytes())
assert h.hexdigest()==ver['ledger_sha256'] and ver['source']==freeze['source_sha256']
for filename,digest in json.loads(Path('old-ledger.json').read_bytes()).items():
 b=(a.old/filename).read_bytes()
 assert hashlib.sha1(f"blob {len(b)}\0".encode()+b).hexdigest()==digest
scope=json.loads((a.new.parent/'scope.json').read_bytes())
if scope['full_old']:
 for f in sorted((a.new.parent/'base').glob('*.json')):
  z=json.loads(f.read_bytes())
  assert z['binary_sha256']==freeze['files']['build/base']
  z['score']=str(z['score']);by['incumbent'][z['file']]=z
 assert len(list((a.new.parent/'base').glob('*.json')))==N
for f in sorted(a.new.glob('*.json')):
 z=json.loads(f.read_text())
 assert z['file'] not in by['candidate'] and z['binary_sha256']==freeze['binary_sha256']
 by['candidate'][z['file']]=z
assert all(len(v)==N for v in by.values())
def active(r):
 n,d,q=map(int,(r['N'],r['D'],r['Q']))
 return q<10*n and d>=3
outside=[r['file']for r in meta if not active(r) and by['candidate'][r['file']]['output_sha256']!=by['incumbent'][r['file']]['output_sha256']]
assert outside==scope['outside_changes']
raw={k:[int(v[r['file']]['score']) for r in meta] for k,v in by.items()}
d=hashlib.sha256()
old=[0]*ENT
added={k:[0]*ENT for k in by};own={k:0 for k in by};ref=own.copy();wins=own.copy();records=[]
sc=Counter()
for i,(col,r) in enumerate(zip(zip(*hist),meta,strict=True)):
 u=r['file'];path=a.cases/(u+'.txt');data=path.read_bytes();d.update(data);ih=sha(data)
 assert tuple(map(int,data.splitlines()[0].split()))==tuple(int(r[k]) for k in ('N','D','Q'))
 for k,item in by.items():
  cur=item[u];assert all(cur[m]==r[m] for m in r) and cur['input_sha256']==ih and float(cur['seconds'])<2
 pop=Counter(s for s in col if s>=0)
 prev=0;opts={}; fx={}
 for k,v in raw.items():
  s=v[i];b=sum(n for t,n in pop.items() if t<s);ties=pop[s]
  p0=points(ENT,b,ties); p1=points(ENT+1,b,ties)
  assert p0==check_round(ENT,b,ties) and p1==check_round(ENT+1,b,ties)
  ref[k]+=p0;own[k]+=p1;fx[k]=(b,ties,p0,p1)
  wins[k]+=s<col[winner] and col[winner]>=0
 for s in sorted(pop):
  eq=pop[s]-1
  opts[s]=(points(ENT,prev,eq),*[points(ENT+1,prev+int(v[i]<s),eq+int(v[i]==s)) for v in raw.values()])
  prev+=pop[s]
 for j,s in enumerate(col):
  if s<0:continue
  pt=opts[s];old[j]+=pt[0]
  for k,t in zip(added,pt[1:],strict=True):added[k][j]+=t
 row=dict(r,input_sha256=ih,eijirou_absolute=col[winner],archived_points=opts[col[winner]][0] if col[winner]>=0 else 0)
 for k,rows in by.items():
  row.update({f'{k}_{m}':rows[u][m] for m in ('score','seconds','output_sha256')})
  row[f'{k}_winner_added']=opts[col[winner]][1+list(added).index(k)] if col[winner]>=0 else 0
  row.update(dict(zip((f'{k}_better',f'{k}_ties',f'{k}_fixed',f'{k}_added'),fx[k],strict=True)))
 records.append(row)
assert d.hexdigest()==KNOWN['all_cases']
assert max(old)==old[winner]==RS and sum(t==RS for t in old)==1
if not scope['full_old']:
 assert sum(raw['incumbent'])==1604112484 and own['incumbent']==484175230450
 assert added['incumbent'][winner]==492733839949
result=dict(official_cases=N,historical_entrants=ENT,changed_scope=freeze["scope"],matrix_max_absolute=matrix_peak,official_winner=[WIN,RS],
 public_hashes=KNOWN,arms={},slices={},scope_audit=scope,protected_ok=not bool(outside))
for k,v in raw.items():
 i=max(range(ENT),key=lambda q:added[k][q])
 w=[(x<y,x==y,x>y) for x,y in zip(v,raw['incumbent'],strict=True)]
 totals=added[k]
 result['arms'][k]=dict(absolute=sum(v),fixed_points=ref[k],fixed_virtual_rank=1+sum(t>ref[k] for t in old),
  own_added=own[k],winner_added=totals[winner],best_added=[names[i],totals[i]],added_rank=1+sum(t>own[k] for t in totals),
  added_ties=sum(t==own[k] for t in totals),beats_winner_cases=wins[k],
  vs_incumbent=[sum(z) for z in zip(*w)],seconds_max=max(float(x['seconds']) for x in by[k].values()),
  seconds_median=statistics.median(float(x['seconds']) for x in by[k].values()))
for name,good in [('low',lambda n,d,q:q<3*n),('mid',lambda n,d,q:3*n<=q<10*n),('high',lambda n,d,q:q>=10*n),('d2',lambda n,d,q:d==2),('D3_7',lambda n,d,q:3<=d<=7),('D8plus',lambda n,d,q:d>=8),('high_d2',lambda n,d,q:q>=10*n and d==2),('high_D8',lambda n,d,q:q>=10*n and d>=8),('targeted',lambda n,d,q:q<10*n and d>=3),('outside_targeted',lambda n,d,q:not(q<10*n and d>=3)),('mid_D2',lambda n,d,q:3*n<=q<10*n and d==2),('mid_D3_7',lambda n,d,q:3*n<=q<10*n and 3<=d<=7)]:
 ii=[i for i,z in enumerate(meta) if good(*(int(z[k]) for k in ('N','D','Q')))]
 result['slices'][name]={k:dict(n=len(ii),absolute=sum(v[i] for i in ii),fixed=sum(records[i][f'{k}_fixed'] for i in ii),added=sum(records[i][f'{k}_added'] for i in ii),winner_added=sum(records[i][f'{k}_winner_added'] for i in ii)) for k,v in raw.items()}
a.out.mkdir(parents=True,exist_ok=True)
for i in range(0,N,250):
 with (a.out/f'cases-{i:04d}.csv').open('w') as f:
  w=csv.DictWriter(f,fieldnames=list(records[0]),lineterminator='\n');w.writeheader();w.writerows(records[i:i+250])
(a.out/'summary.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps({k:v for k,v in result.items() if k not in ('slices','public_hashes')},indent=2))
