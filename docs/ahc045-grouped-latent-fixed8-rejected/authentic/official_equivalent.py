"""Independent official-style score plus an extra, non-legality small MST audit."""
import math
from matching_tape import tape
def official_score(raw,out):
    z=list(map(int,raw.split()))
    n,m,max_q,l,w=z[:5];counts=z[5:5+m]
    true=z[5+m+4*n:];xy=list(zip(true[::2],true[1::2],strict=True))
    assert len(xy)==n and len(counts)==m and sum(counts)==n
    Q,G,T=tape(counts,out)
    assert len(Q)<=max_q
    for q in Q:assert 2<=len(q)<=l and len(set(q))==len(q) and all(0<=v<n for v in q)
    assert len(G)==m and sorted(v for g in G for v in g)==list(range(n))
    def d(a,b):
        x,y=xy[a];u,v=xy[b]
        return math.isqrt((x-u)**2+(y-v)**2)
    def join(parent,a,b):
        while parent[a]!=a:a=parent[a]
        while parent[b]!=b:b=parent[b]
        if a==b:return False
        parent[a]=b;return True
    road=0;bad=[]
    for h,(g,tree,k)in enumerate(zip(G,T,counts,strict=True)):
        assert len(g)==k and len(tree)==k-1
        p={v:v for v in g}
        true_tree=[]
        for a,b in tree:
            assert a in p and b in p and join(p,a,b)
            road+=d(a,b);true_tree.append((min(a,b),max(a,b)))
        if 3<=k<=l:
            q={v:v for v in g};order=sorted(g);canon=[]
            for _,a,b in sorted((d(a,b),a,b)for j,a in enumerate(order)for b in order[j+1:]):
                if join(q,a,b):canon.append((a,b))
            if sorted(true_tree)!=sorted(canon):bad.append(h)
    return dict(score=road,small_nonoptimal=bad,queries=len(Q))
