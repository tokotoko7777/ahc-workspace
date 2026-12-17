#!/usr/bin/env python3
"""Audits data identities first, then exact AHC048 joint standings on the matched 2,000."""
from pathlib import Path
import argparse,csv,hashlib,json,statistics
N=2000;ENTRANTS=1205;M=10**9;LEAD="montplusa";TOP=1_129_730_769_846
OLD_RANK=116;OLD=234_169_781_763;OLD_ABS=360_100_994
REF="764f372353bea98153b866ebebd608f6a5b07c4f"
HASH={
 'seeds':'e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04',
 'inputs':'c4064cc9e3d27cf176f1b3d14ab610a9c4834b51d0998b76858738c479c8447d',
 'scores':'94707ef0dc8cdf6d2fac510234b75854a6f5b1aff78687d4210d00d9a23ab715',
 'ranks':'f508689778e04cca6609c574c666ef7087a53449580666b782b72afe030a81ac',
 'ordered_inputs':'3d91fa81c7754e84a9be15f1eadae75f1d60ee32d28bc4d9ac50bf1a3dc97408',
}
def sha(b):return hashlib.sha256(b).hexdigest()
def git_sha(b):return hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()
def R(x,b):return 0 if x<=0 else (2*M*b+x)//(2*x)
def R2(x,b):
 if x<=0:return 0
 q,r=divmod(M*b,x)
 return q+int(2*r>=x)
def total(v,m):return sum(R(a,b) for a,b in zip(v,m,strict=True))
def total2(v,m):return sum(R2(a,b) for a,b in zip(v,m,strict=True))
p=argparse.ArgumentParser()
p.add_argument('root',type=Path);p.add_argument('--new',type=Path)
a=p.parse_args()
base=a.root;arc=base/'archive';old=base/'old-ledger';cases=base/'cases'
for k in ('seeds','inputs','scores','ranks'):
 assert sha((arc/k).read_bytes())==HASH[k],k
with (base/'old-blob-manifest.tsv').open() as f:
 blobs={q['name']:(q['git_blob'],int(q['size'])) for q in csv.DictReader(f,delimiter='\t')}
assert set(blobs)=={f'case-{i:04d}.csv' for i in range(0,N,100)}|{'summary.json'}
for name,(want,length) in blobs.items():
 b=(old/name).read_bytes();assert len(b)==length and git_sha(b)==want,name
metadata=list(csv.DictReader((arc/'inputs').open()))
ids=(arc/'seeds').read_text().splitlines()
assert len(ids)==len(set(ids))==len(metadata)==N
assert [q['seed'] for q in metadata]==ids
assert [q['file'] for q in metadata]==[f'{i:04d}' for i in range(N)]
made=list(csv.DictReader((base/'gen-current.csv').open()))
assert len(made)==N
assert [[z[k] for k in ('file','seed','K','T','D')] for z in made]==[[z[k] for k in ('file','seed','K','T','D')] for z in metadata]
historical={}
with (arc/'scores').open() as f:
 reader=csv.reader(f);header=next(reader);assert header[:2]==['min',str(M)]
 for who,*v in reader:
  assert who not in historical and len(v)==N
  historical[who]=list(map(int,v))
assert len(historical)==ENTRANTS
mins=[min(x for x in group if x>0) for group in zip(*historical.values(),strict=True)]
if len(header)==N+2:assert list(map(int,header[2:]))==mins
ranks=json.loads((arc/'ranks').read_text())
assert [x['UserScreenName'] for x in ranks if x['Place']==1]==[LEAD]
original={k:total(v,mins) for k,v in historical.items()}
assert max(original,key=original.get)==LEAD and original[LEAD]==TOP
assert total2(historical[LEAD],mins)==TOP
prior=[]
for off in range(0,N,100):prior+=list(csv.DictReader((old/f'case-{off:04d}.csv').open()))
assert len(prior)==N
archive_summary=json.loads((old/'summary.json').read_text())
assert archive_summary['hashes']==HASH
assert archive_summary['arms']['portfolio']['common']==OLD and archive_summary['arms']['portfolio']['rank']==OLD_RANK
nodes=[];ordered=hashlib.sha256()
for i,(m,b) in enumerate(zip(metadata,prior,strict=True)):
 assert all(m[k]==b[k] for k in ('seed','file','K','T','D'))
 raw=(cases/(m['file']+'.txt')).read_bytes();ordered.update(raw);h=sha(raw)
 assert b['input_sha256']==h,m['file']
 n,k,t,s,d=map(int,raw.splitlines()[0].split())
 assert [n,t]==[20,1000] and [k,s,d]==[int(m[k]) for k in ('K','T','D')]
 assert int(b['archive_min'])==int(b['joint_min'])==mins[i]
 assert int(b['leader_absolute'])==historical[LEAD][i]
 assert int(b['portfolio_ops'])<=s and 0<float(b['portfolio_wall_s'])<3
 nodes.append(dict(file=m['file'],seed=m['seed'],input_sha=h,K=k,T=s,D=d,old_cost=int(b['portfolio_cost']),
       old_pours=int(b['portfolio_pours']),old_ops=int(b['portfolio_ops']),old_wall=float(b['portfolio_wall_s']),
       old_frac_splits=int(b['portfolio_fractional_splits']),old_output_sha=b['portfolio_out_sha'],
       base_min=mins[i],leader_cost=historical[LEAD][i]))
assert ordered.hexdigest()==HASH['ordered_inputs']
y=[x['old_cost'] for x in nodes]
assert sum(y)==OLD_ABS and total(y,mins)==total2(y,mins)==OLD and all(b<=x for b,x in zip(mins,y,strict=True))
assert 1+sum(x>OLD for x in original.values())==OLD_RANK
proof=dict(sha=HASH,n=N,historical=ENTRANTS,original_winner=[LEAD,TOP],old_relative=OLD,
           old_rank=OLD_RANK,old_absolute=OLD_ABS,old_git_ref=REF,
           ranks_records=len(ranks),old_fractional=sum(x['old_frac_splits']>0 for x in nodes))
if a.new is None:
 with (base/'verified-cases.csv').open('w') as f:
  w=csv.DictWriter(f,fieldnames=list(nodes[0]),lineterminator='\n')
  w.writeheader();w.writerows(nodes)
 (base/'preflight.json').write_text(json.dumps(proof,indent=2)+'\n')
 print(json.dumps(proof,indent=2))
 raise SystemExit(0)
seen={}
for f in sorted(a.new.glob('worker-*/results.csv')):
 for v in csv.DictReader(f.open()):
  assert v['file'] not in seen
  seen[v['file']]=v
assert set(seen)=={t['file'] for t in nodes}
for t in nodes:
 v=seen[t['file']]
 assert t['input_sha']==v['input_sha'] and t['seed']==v['seed']
 t.update({k:v[k] for k in ('status','worker','wall','cpu','legacy_us','draw_us','selected','final_q',
                                'cost','pours','ops','error','output_sha')})
 cost=int(t['cost'])
 if t['status']=='ok':
  assert cost>0 and 0<float(t['wall'])<3 and int(t['pours'])>=1000 and int(t['ops'])<=t['T']
for t in nodes:
 t['new_abs_valid']=int(t['cost']) if t['status']=='ok' else 0
x=[t['new_abs_valid'] for t in nodes]
joint=[min(p,q,a0 if a0>0 else p) for p,q,a0 in zip(mins,y,x,strict=True)]
rank={k:total(v,joint) for k,v in historical.items()}
lead=max(rank,key=rank.get)
newtotal=total(x,joint);oldtotal=total(y,joint)
assert newtotal==total2(x,joint) and oldtotal==total2(y,joint) and rank[lead]==total2(historical[lead],joint)
nrank=1+sum(r>newtotal for r in rank.values())  # hypothetical replacement of the comparison solution
orank=1+sum(r>oldtotal for r in rank.values())
def wtl(xs,ys):
 return [sum(a>0 and a<b for a,b in zip(xs,ys,strict=True)),
         sum(a==b for a,b in zip(xs,ys,strict=True)),
         sum(a<=0 or a>b for a,b in zip(xs,ys,strict=True))]
for i,t in enumerate(nodes):
 t.update(joint_min=joint[i],old_relative=R(y[i],joint[i]),new_relative=R(x[i],joint[i]),leader_relative=R(t['leader_cost'],joint[i]))
slices={}
for name,criteria in [('all',lambda t:True),('lowD',lambda t:t['D']<100),
                     ('mediumD',lambda t:100<=t['D']<1000),('highD',lambda t:t['D']>=1000),
                     ('shortT',lambda t:t['T']<=6000),('legacy_fractional',lambda t:t['old_frac_splits']>0),
                     ('no_legacy_fraction',lambda t:not t['old_frac_splits']>0)]:
 selected=[t for t in nodes if criteria(t)]
 a0=[t['old_cost'] for t in selected];a1=[t['new_abs_valid'] for t in selected]
 slices[name]=dict(n=len(selected),old_abs=sum(a0),new_abs=sum(a1),wtl=wtl(a1,a0),
      old_relative=sum(t['old_relative'] for t in selected),new_relative=sum(t['new_relative'] for t in selected),
      old_ops=sum(t['old_ops'] for t in selected),new_ops=sum(int(t['ops']) for t in selected),
      bytes_identical=sum(t['old_output_sha']==t['output_sha'] for t in selected),
      new_uses_moving=sum(t['selected']=='1' for t in selected))
final=dict(**proof,valid=sum(v>0 for v in x),rank_certified=all(v>0 for v in x),joint_winner=[lead,rank[lead]],
      old_joint_relative=oldtotal,old_joint_rank=orank,new_joint_relative=newtotal,new_joint_rank=nrank,
      equal_history_scores=sum(r==newtotal for r in rank.values()),delta_relative=newtotal-oldtotal,
      gap_to_joint_leader=rank[lead]-newtotal,changed_minima=sum(a!=b for a,b in zip(mins,joint,strict=True)),
      max_wall_parallel=max(float(v['wall']) for v in nodes),max_cpu_parallel=max(float(v['cpu']) for v in nodes),
      max_draw_us_parallel=max(int(v['draw_us']) for v in nodes),slices=slices)
(a.new/'audit.json').write_text(json.dumps(final,indent=2)+'\n')
for i in range(0,N,100):
 with (a.new/f'audit-{i:04d}.csv').open('w') as f:
  w=csv.DictWriter(f,fieldnames=list(nodes[0]),lineterminator='\n');w.writeheader();w.writerows(nodes[i:i+100])
print(json.dumps(final,indent=2))
