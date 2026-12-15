#!/usr/bin/env python3
"""Exact full AHC048 historical rank replay from the public numeric case matrix."""
import argparse,csv,hashlib,json,statistics
from pathlib import Path
N=2000;P=1205;K=10**9;TOP=1129730769846;WIN='montplusa'
H={
 'seeds':'e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04',
 'inputs':'c4064cc9e3d27cf176f1b3d14ab610a9c4834b51d0998b76858738c479c8447d',
 'scores':'94707ef0dc8cdf6d2fac510234b75854a6f5b1aff78687d4210d00d9a23ab715',
 'ranks':'f508689778e04cca6609c574c666ef7087a53449580666b782b72afe030a81ac',
 'ordered_inputs':'3d91fa81c7754e84a9be15f1eadae75f1d60ee32d28bc4d9ac50bf1a3dc97408',
}
def sha(x):return hashlib.sha256(x).hexdigest()
def rel(x,b):return (2*K*b+x)//(2*x) if x>0 else 0
def alternate(x,b):
    if x<=0:return 0
    a,z=divmod(K*b,x)
    return a+(2*z>=x)
def total(a,b):return sum(rel(x,y) for x,y in zip(a,b,strict=True))
p=argparse.ArgumentParser()
for k in ('archive','cases','baseline','out'):p.add_argument(k,type=Path)
p.add_argument('--new',type=Path,action='append',default=[]);a=p.parse_args()
for k in ('seeds','inputs','scores','ranks'):assert sha((a.archive/k).read_bytes())==H[k],k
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
for path in (a.baseline,*a.new):
    for f in sorted(path.glob('full-*.csv')):
        for r in csv.DictReader(f.open()):
            col=arms.setdefault(r['arm'],{})
            assert r['file'] not in col;col[r['file']]=r
assert all(len(v)==N for v in arms.values()) and 'incumbent' in arms
raw={k:[int(x[v['file']]['cost']) for v in meta] for k,x in arms.items()}
joint=[min(z) for z in zip(b,*raw.values(),strict=True)]
rank={k:total(v,joint) for k,v in h.items()}
winner=max(rank,key=rank.get)
assert sum(alternate(i,j) for i,j in zip(h[winner],joint,strict=True))==rank[winner]
digest=hashlib.sha256(); rows=[]
for i,x in enumerate(meta):
    u=x['file'];inp=(a.cases/(u+'.txt')).read_bytes();digest.update(inp);hh=sha(inp)
    head=list(map(int,inp.splitlines()[0].split()))
    assert head[0]==20 and head[2]==1000 and [head[k] for k in (1,3,4)]==[int(x[k]) for k in ('K','T','D')]
    row=dict(x,input_sha256=hh,archive_min=b[i],joint_min=joint[i],leader_absolute=h[WIN][i])
    for k,r in arms.items():
        v=r[u]
        assert v['seed']==x['seed'] and v['input_sha']==hh and float(v['wall_s'])<3 and int(v['ops'])<=head[3]
        assert int(v['pours'])>=1000 and int(v['discard'])==0 and abs(float(v['end_mass'])-(int(v['pours'])-1000))<1e-6
        row.update({f'{k}_{z}':v[z] for z in ('cost','pours','ops','merges','splits','fractional_splits','error','wall_s','out_sha')})
    rows.append(row)
assert digest.hexdigest()==H['ordered_inputs']
result=dict(cases=N,entrants=P,original_winner=[WIN,TOP],joint_winner=[winner,rank[winner]],winner_common=rank[WIN],
            changed_minima=sum(x!=y for x,y in zip(b,joint,strict=True)),hashes=H,arms={},slices={})
for k,x in raw.items():
    m=arms[k];v=total(x,joint)
    assert sum(alternate(i,j) for i,j in zip(x,joint,strict=True))==v
    solo=[min(i,j) for i,j in zip(b,x,strict=True)]
    absolute=sum(x)
    paint=sum(int(v['D'])*(int(v['pours'])-1000) for v in m.values())
    result['arms'][k]=dict(absolute=absolute,fixed=total(x,b),common=v,rank=1+sum(u>v for u in rank.values()),
       ties=sum(u==v for u in rank.values()),solo=total(x,solo),winner_solo=total(h[WIN],solo),
       seconds_max=max(float(y['wall_s']) for y in m.values()),seconds_median=statistics.median(float(y['wall_s']) for y in m.values()),
       case_minima_up=sum(i!=j for i,j in zip(b,solo,strict=True)),
       pours=sum(int(z['pours']) for z in m.values()),merges=sum(int(z['merges']) for z in m.values()),
       max_ops=max(int(z['ops']) for z in m.values()),paint_cost=paint,color_cost=absolute-N-paint,
       fractional_cases=sum(int(z['fractional_splits'])>0 for z in m.values()),
       split_count=sum(int(z['splits']) for z in m.values()),
       wtl_vs_incumbent=[sum(i<j for i,j in zip(x,raw['incumbent'],strict=True)),
          sum(i==j for i,j in zip(x,raw['incumbent'],strict=True)),sum(i>j for i,j in zip(x,raw['incumbent'],strict=True))])
if 'candidate' in raw and 'portfolio' in raw:
    x=raw['candidate'];y=raw['portfolio']
    result['portfolio_vs_candidate_wtl']=[sum(j<i for i,j in zip(x,y,strict=True)),sum(i==j for i,j in zip(x,y,strict=True)),sum(j>i for i,j in zip(x,y,strict=True))]
for k,good in [('low_D',lambda d:d<100),('medium_D',lambda d:100<=d<1000),('high_D',lambda d:d>=1000),('tight_T',lambda d:False)]:
    ids=[i for i,t in enumerate(meta) if good(int(t['D'])) or k=='tight_T' and int(t['T'])<=6000]
    result['slices'][k]={g:dict(n=len(ids),absolute=sum(v[i] for i in ids),relative=sum(rel(v[i],joint[i]) for i in ids)) for g,v in raw.items()}
a.out.mkdir(parents=True,exist_ok=True)
for off in range(0,N,100):
    with (a.out/f'case-{off:04d}.csv').open('w') as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows[off:off+100])
(a.out/'summary.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps({k:v for k,v in result.items() if k not in ('slices','hashes')},indent=2))
