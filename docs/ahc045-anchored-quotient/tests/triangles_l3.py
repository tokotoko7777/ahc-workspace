#!/usr/bin/env python3
"""L=3 only: one previously known comparison + one new triangle certifies two exchanged leaves.
Research-only replay. Recover historical MST responses; consider no unseen reply until offers
are fixed using rectangles and those responses; audit true lengths in a separate phase.
"""
import argparse,csv,gzip,json,math
from collections import defaultdict
from pathlib import Path
from verify_path_certificate import mst
p=argparse.ArgumentParser()
p.add_argument('rows',nargs='+',type=Path)
p.add_argument('--out',type=Path,required=True)
a=p.parse_args()
base=Path(__file__).resolve().parent.parent
pool=[]
def ec(a,b):return (min(a,b),max(a,b))
for file in a.rows:
 for z in csv.DictReader(file.open()):
  if z['l']!='3':continue
  s=file.stem.split('-',1)[-1];i=z['file'];raw=base/'raw'/file.stem
  txt=(base/'dev'/s/'in'/(i+'.txt')).read_bytes()
  log=gzip.decompress((raw/f'{i}-{z["arm"]}.out.gz').read_bytes())
  n,m,Q,L,W=map(int,txt.splitlines()[0].split());assert L==3
  sz=list(map(int,txt.splitlines()[1].split()))
  boxes=[tuple(map(int,b.split())) for b in txt.splitlines()[2:n+2]]
  script=log.splitlines();nq=script.index(b'!');j=nq+1
  asks=[set(map(int,r.split()[2:])) for r in script[:nq]]
  # Read back only oracle answers for the *already emitted* shapes.
  def read_oracle(q):
    private=[tuple(map(int,x.split())) for x in txt.splitlines()[n+2:]]
    return [(u,v) for u,v,w in mst(q,private)]
  observed=[read_oracle(q) for q in asks]
  strict=defaultdict(set)
  for q,R in zip(asks,observed,strict=True):
    if len(q)!=3:continue
    u,v,w=sorted(q)
    [missing]=set((ec(u,v),ec(u,w),ec(v,w)))-set(R)
    strict[missing].update(R)
  closure={(old,new) for old,low in strict.items() for new in low|{nxt for e in low for nxt in strict.get(e,())}}
  owner={};leaf=[];parents={}
  mid=[((x0+x1)//2,(y0+y1)//2) for x0,x1,y0,y1 in boxes]
  for h,k in enumerate(sz):
    V=list(map(int,script[j].split()))
    for v in V:owner[v]=h
    if k>L:
      adj=defaultdict(list)
      for e in script[j+1:j+k]:
        x,y=map(int,e.split());adj[x].append(y);adj[y].append(x)
      for x in V:
        if len(adj[x])==1:leaf.append(x);parents[x]=adj[x][0]
    j+=k
  def midw(u,v):
    return math.hypot(mid[u][0]-mid[v][0],mid[u][1]-mid[v][1])
  def bounds(u,v,lb):
    a,b,c,d=boxes[u];e,f,g,h=boxes[v]
    if lb:
      x,y=max(0,a-f,e-b),max(0,c-h,g-d)
    else:
      x,y=max(b-e,f-a),max(d-g,h-c)
    return math.isqrt(x*x+y*y)
  def order(after,before):
    return ((before,after) in closure or
            bounds(*after,False)<=bounds(*before,True))
  zero=[];offer=[];consider=0;comparisons=0;made=set()
  parsed={tuple(sorted(S)) for S in asks}
  own={v:midw(v,parents[v]) for v in leaf}
  for x in leaf:
    u=parents[x]
    near=sorted((midw(y,u)+midw(x,parents[y])-own[y],y) for y in leaf if owner[y]!=owner[x])[:10]
    for diff,y in near:
      gain=own[x]-diff
      if gain<max(2,.012*W):continue
      if ec(x,y) in made:continue
      made.add(ec(x,y));v=parents[y]
      ox,oy=ec(u,x),ec(v,y)
      nx,ny=ec(u,y),ec(v,x)
      consider+=1
      for old1,old2 in [(ox,oy),(oy,ox)]:
        k=order(nx,old1);l=order(ny,old2);comparisons+=k+l
        if k and l:zero.append((gain,x,y,(nx,old1),(ny,old2)));continue
        if k==l:continue
        after,no=(ny,old2) if k else (nx,old1)
        ask=tuple(sorted(set(after+no)));assert len(ask)==3
        if ask not in parsed:
          offer.append((gain,x,y,ask,after,no))
  # Do not use future response to select or rank. All decisions up to here
  # depend only on public rectangles and already visible historical replies.
  fixed=sorted(offer,key=lambda z:(-z[0],z[1:]))[:24]
  selected=sorted(zero,key=lambda z:(-z[0],z[1:]))
  xy=[tuple(map(int,x.split())) for x in txt.splitlines()[n+2:]]
  def truew(u,v):return math.isqrt((xy[u][0]-xy[v][0])**2+(xy[u][1]-xy[v][1])**2)
  def help(x,y):
    u,v=parents[x],parents[y]
    return truew(u,x)+truew(v,y)-truew(u,y)-truew(v,x)
  valid=[];busy=set()
  for ne,x,y,*info in selected:
    assert help(x,y)>=0
    if not (busy&{x,y,parents[x],parents[y]}):
      busy|={x,y,parents[x],parents[y]}
      valid.append(help(x,y))
  strict_new=[]
  for ne,x,y,S,after,before in fixed:
    R=read_oracle(S)
    if after in R and before not in R:
      g0=help(x,y);assert g0>=0
      strict_new.append((x,y,g0))
  pool.append(dict(file=i,seed=z['seed'],m=m,q=nq,leaves=len(leaf),plausible=consider,prior_comparisons=comparisons,
       zero_moves=len(valid),zero_gain=sum(valid),offers=len(offer),priced=len(fixed),strict_hypothetical=sum(h>0 for x,y,h in strict_new),
       upper_hypothetical=sum(h for x,y,h in strict_new)))
a.out.write_text(json.dumps(pool,indent=2)+'\n')
print('curated diagnostic only:',len(pool),'cases')
print({k:sum(r[k] for r in pool) for k in ('leaves','plausible','prior_comparisons','zero_moves','zero_gain','offers',
    'priced','strict_hypothetical','upper_hypothetical')})
