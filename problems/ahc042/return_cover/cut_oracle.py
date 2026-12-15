#!/usr/bin/env python3
"""Optional special case: compare a bipartite threshold-chain cut to subset DP."""
import collections,random

INF=10**6
def make_rays(n, f, x):
    rays=[]
    for axis in range(2):
        for line in range(n):
            for sign in range(2):
                prefix=0;options=[]
                grid=[(line,i) if axis==0 else (i,line) for i in range(n)]
                if sign:grid.reverse()
                for d,ij in enumerate(grid,1):
                    if ij in f:break
                    if ij in x:
                        item=x[ij];prefix|=1<<item
                        options.append((d,item,prefix))
                if options:rays.append((axis,options))
    return rays

def covers(k,rays):
    all=(1<<k)-1
    t=[INF]*(all+1);t[0]=0
    for m in range(all):
        if t[m]>=INF:continue
        for axis,ops in rays:
            for d,q,bits in ops:
                t[m|bits]=min(t[m|bits],t[m]+2*d)
    return t[all]

def threshold_cut(k,rays):
    nodes=2
    where=[[[],[]] for j in range(k)]
    variables=[]
    for axis,ops in rays:
        ray=[]
        for d,item,bits in ops:
            where[item][axis].append(nodes);ray.append((nodes,d));nodes+=1
        variables.append((axis,ray))
    if any(len(a)>1 or len(b)>1 for a,b in where):return None
    s=0;t=1
    graph=[{} for i in range(nodes)]
    def add(a,b,c):
        graph[a][b]=graph[a].get(b,0)+c
        graph[b].setdefault(a,0)
    for axis,ray in variables:
        prev=None;old=0
        for v,d in ray:
            if axis==0:
                add(v,t,2*(d-old))
                if prev is not None:add(v,prev,INF)
            else:
                add(s,v,2*(d-old))
                if prev is not None:add(prev,v,INF)
            prev,old=v,d
    for H,V in where:
        assert H or V
        if H and V:add(V[0],H[0],INF)
        elif H:add(s,H[0],INF)
        else:add(V[0],t,INF)
    total=0
    while True:
        p={s:s};q=collections.deque([s])
        while q and t not in p:
            a=q.popleft()
            for b,c in graph[a].items():
                if c>0 and b not in p:p[b]=a;q.append(b)
        if t not in p:break
        z=t;delta=INF
        while z!=s:
            b=p[z];delta=min(delta,graph[b][z]);z=b
        z=t
        while z!=s:
            b=p[z];graph[b][z]-=delta;graph[z][b]+=delta;z=b
        total+=delta
    covered=set();price=0
    for axis,ops in variables:
        h=0
        for v,d in ops:
            if (v in p)==(axis==0):h=max(h,d)
        price+=2*h
        if axis==0:
            for i,xy in enumerate(where):
                if xy[0] and xy[0][0] in p:covered.add(i)
        else:
            for i,xy in enumerate(where):
                if xy[1] and xy[1][0] not in p:covered.add(i)
    assert price==total and len(covered)==k
    return total

def main():
    random_ = random.Random(420159)
    ncase=1100;used=0
    for g in range(ncase):
        n=8 if g%2 else 20
        cells=[(i,j) for i in range(n) for j in range(n)]
        while True:
            f=set(random_.sample(cells,2*n))
            accessible=set()
            for axis in range(2):
                for j in range(n):
                    for direction in range(2):
                        p=[(i,j) if axis else (j,i) for i in range(n)]
                        if direction:p.reverse()
                        for v in p:
                            if v in f:break
                            accessible.add(v)
            if len(accessible)>=11:break
        k=random_.randint(3,11)
        x={p:i for i,p in enumerate(random_.sample(sorted(accessible),k))}
        rays=make_rays(n,f,x)
        cut=threshold_cut(k,rays)
        if cut is not None:
            assert cut==covers(k,rays)
            used+=1
    print(f"{used}/{ncase} synthetic boards meet one direction per axis; all flow/DP/cut certificates match.")
if __name__=='__main__':main()
