"""Independent synthetic proof check; not used in the frozen solver or its gate."""
import random
import argparse
from collections import Counter
P=argparse.ArgumentParser();P.add_argument("--trials",type=int,default=24000)
a=P.parse_args()
r=random.Random(782912)
def part(V,E,at):
    g={x:[] for x in V}
    for i,j in E:g[i].append(j);g[j].append(i)
    found={at};q=[at]
    for x in q:
        for y in g[x]:
            if y not in found:q.append(y);found.add(y)
    return found
def tree(V,E):
    return len(E)==len(V)-1 and all(x in V and y in V for x,y in E) and part(V,E,min(V))==V
def draw(V):
    arr=list(V);r.shuffle(arr)
    return [(x,r.choice(arr[:i])) for i,x in enumerate(arr) if i]
def mst(U,w):
    old={i:i for i in U}
    def find(x):
        while old[x]!=x:x=old[x]
        return x
    ans=[]
    for _,x,y in sorted((d,x,y) for (x,y),d in w.items() if x in U and y in U):
        a,b=find(x),find(y)
        if a!=b:old[a]=b;ans.append((x,y))
    return ans
def decomp(C,F,at,edges):
    K=[(x,y) for x,y in edges if x in C and y in C]
    U=F|{at}
    T=[e for e in edges if e not in K]
    return tree(C,K) and tree(U,T) and len(set(K)&set(T))==0
E=[(0,2),(2,1),(1,3)]
assert part(set(range(4)),[(0,2),(1,3)],0)=={0,2}, "size alone would accept same-component anchors"
assert not decomp({0,1},{2,3},0,[(0,1),(0,2),(1,3)]), "two anchor interfaces are illegal"
cnt=Counter()
for z in range(a.trials):
    ca,cb,fa,fb=r.randint(2,5),r.randint(2,5),r.randint(1,6),r.randint(1,6)
    pool=list(range(ca+cb+fa+fb));r.shuffle(pool)
    A,B,F,G=map(set,(pool[:ca],pool[ca:ca+cb],pool[ca+cb:ca+cb+fa],pool[-fb:]))
    a0=r.choice(sorted(A));b0=r.choice(sorted(B))
    A0=F|{a0};B0=G|{b0};U=A0|B0
    w={(i,j):r.randint(0,100) for i in pool for j in pool if i<j}
    def weight(E):return sum(w[tuple(sorted(e))] for e in E)
    cA,cB,fA,fB=map(draw,(A,B,A0,B0))
    assert decomp(A,F,a0,cA+fA) and decomp(B,G,b0,cB+fB)
    T=mst(U,w)
    assert tree(U,T)
    whole=weight(cA+cB+fA+fB)
    for i,(x,y) in enumerate(T):
        if (x in A0)==(y in A0):continue
        rem=T[:i]+T[i+1:]
        XA=part(U,rem,a0);XB=U-XA
        if len(XA)!=len(A0) or b0 not in XB:continue
        DA,DB=XA-{a0},XB-{b0}
        if DA==F:continue
        R=[(s,t) for s,t in rem if s in XA]
        S=[(s,t) for s,t in rem if s in XB]
        assert all(t in XA for s,t in R) and all(t in XB for s,t in S)
        assert tree(A|DA,cA+R) and tree(B|DB,cB+S)
        assert (A|DA).isdisjoint(B|DB) and len(A|DA)==ca+fa and len(B|DB)==cb+fb
        saving=whole-weight(cA+cB+R+S)
        assert saving>=0
        cnt.update(valid=1,tied=int(saving==0))
        assert weight(R+S)==weight(mst(XA,w)+mst(XB,w))
print("anchored-fringe synthetic trials",a.trials,"verified",dict(cnt),"; not a live result")
