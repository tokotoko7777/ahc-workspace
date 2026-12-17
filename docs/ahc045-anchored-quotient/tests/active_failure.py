#!/usr/bin/env python3
"""Post-run proof opportunity of actual cross-group queries on the final frozen-in-time tree.
No question generation, acceptance, or timing results depend on this script."""
import argparse,csv,gzip,itertools,json,math
from collections import Counter,defaultdict
from pathlib import Path
from anchor_audit import audit
from anchor_deferred_audit import audit as audit_deferred
from verify_path_certificate import mst
p=argparse.ArgumentParser()
p.add_argument('study',choices=['d2','d3']);p.add_argument('--out',type=Path,required=True)
c=p.parse_args()
base=Path(__file__).resolve().parent.parent
rows=[]
mode='mix' if c.study=='d2' else 'deferred'
for path in (base/'results').glob(c.study+'-*.csv'):
 for v in csv.DictReader(path.open()):
    if v['arm']!=mode:continue
    keyseed=v['seed']
    if int(v['active_probes' if c.study=='d2' else 'fill_mixed'])==0:continue
    source=path.stem.split('-',1)[1]; i=v['file']
    q=base/'raw'/path.stem
    data=(base/'dev'/source/'in'/f'{i}.txt').read_bytes()
    out=gzip.decompress((q/f'{i}-{mode}.out.gz').read_bytes())
    err=gzip.decompress((q/f'{i}-{mode}.log.gz').read_bytes())
    shadow=(audit(data,out,err) if c.study=='d2' else audit_deferred(data,out,err))[-1]
    n,m,Q,L,W=map(int,data.splitlines()[0].split()); sizes=list(map(int,data.splitlines()[1].split()))
    xy=[tuple(map(int,s.split())) for s in data.splitlines()[n+2:]]
    a=shadow.splitlines(); qn=a.index(b'!'); at=qn+1
    group=[]; T=[]; owner={}; leader={}
    for h,s in enumerate(sizes):
      A=set(map(int,a[at].split()))
      G=[tuple(sorted(map(int,e.split()))) for e in a[at+1:at+s]]
      group.append(A);T.append(G)
      for u in A:owner[u]=h
      at+=s
    locked=set();live=[];approved=defaultdict(int)
    for z in err.splitlines():
      lead,*r=z.split()
      if lead==b'ANCHORACTIVE' and c.study=='d2':
        j,l,*S=map(int,r);assert len(S)==l;live.append((j,set(S)))
      if lead==b'ANCHORDEFER' and c.study=='d3':
        j,k,l,*S=map(int,r);assert len(S)==l
        if k==1:live.append((j,set(S)))
      if lead==b'ANCHORMOVE':approved[int(r[0])]+=1
      if lead in (b'D2SPLIT',b'D2REUSE',b'LATEACTION'):locked.update(map(int,r[:2]))
      if lead==b'QFTHREE':locked.update(map(int,r[1:4]))
      if lead==b'QFREPART':locked.update(map(int,r[1:3]))
    def inside(E,S):return [e for e in E if set(e)<=S]
    def branches(S,h):
      N=list(S&group[h])
      for k in range(1,len(N)+1):
       for piece in itertools.combinations(N,k):
        V=set(piece)
        if k==len(group[h]):
          yield (V,None,inside(T[h],V));continue
        if len(group[h])<=L or k<2:continue
        e=inside(T[h],V)
        if len(e)!=k-1:continue
        root={x for a,b in T[h] for x in (a,b) if (a in V)!=(b in V) and x in V}
        assert root
        if len(root)==1:yield V,next(iter(root)),e
    def cost(T):
      return sum(math.isqrt((xy[x][0]-xy[y][0])**2+(xy[x][1]-xy[y][1])**2) for x,y in T)
    for j,S in live:
      R=[(a,b) for a,b,d in mst(S,xy)]
      owners=sorted({owner[u] for u in S});n0=n1=n2=n3=ncap=nroot=max_gain=0
      for h,k in itertools.combinations(owners,2):
        if sizes[h]<=L and sizes[k]<=L:continue
        for (A,x,X),(B,y,Y) in itertools.product(branches(S,h),branches(S,k)):
          n0+=1
          if h in locked or k in locked:continue
          n1+=1
          U=A|B
          F=inside(R,U)
          if len(F)!=len(U)-1:continue
          n2+=1
          for i,(a,b) in enumerate(F):
            old_cross=(a in A)!=(b in A)
            core=F[:i]+F[i+1:]
            adj=defaultdict(list)
            for u,v in core:adj[u].append(v);adj[v].append(u)
            front=[a];seen={a}
            while front:
              for u in adj[front.pop()]:
                if u not in seen:seen.add(u);front.append(u)
            for Z in (seen,U-seen):
              if Z==A or len(Z)!=len(A):continue
              ncap+=1
              if (x is not None and x not in Z) or (y is not None and y in Z):continue
              nroot+=1
              if not old_cross:continue
              gain=cost(X+Y)-cost(core)
              assert gain>=0
              n3+=1;max_gain=max(max_gain,gain)
      if approved[j]:assert n3>0
      rows.append(dict(split=source,seed=keyseed,m=m,l=L,question=j,cities=sorted(S),groups=len(owners),
          clip_possible=n0,unlocked_possible=n1,connected_possible=n2,quota_possible=ncap,roots_possible=nroot,proved=n3,max_direct_gain=max_gain,adopted=approved[j]))
c.out.write_text(json.dumps(rows,indent=2)+'\n')
for k,r in [('all',rows),('natural',[a for a in rows if 'natural' in a['split']])]:
 print(k,len(r),{s:sum(a[s]>0 for a in r) for s in ('clip_possible','unlocked_possible','connected_possible','quota_possible','roots_possible','proved','max_direct_gain','adopted')})
