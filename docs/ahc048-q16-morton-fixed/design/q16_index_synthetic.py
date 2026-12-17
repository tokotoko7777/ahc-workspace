#!/usr/bin/env python3
"""Exact q16 counting-grid versus brute and integer line projection; synthetic only."""
from collections import Counter
from itertools import combinations
import json
import random
Q=16
B=5
LEAVES=1<<(3*B)
LIM=(1<<64)-1

def key(terms): 
    a=tuple(x for v in terms for x in v)
    k=len(terms)<<30
    for i,x in enumerate(a):k|=x<<(25-5*i)
    return k

def unpack(k):
    return tuple(((k>>(25-10*i))&31,(k>>(20-10*i))&31) for i in range(k>>30))

def dist(a,b):
    x=a[0]-b[0];y=a[1]-b[1];z=a[2]-b[2]
    return x*x+y*y+z*z

def weighted(C,w):
    return tuple(sum(C[i][j]*a for i,a in w) for j in range(3))
def recipe(C,w):return weighted(C,w),key(w)
def basis(C):
    for i in range(len(C)):yield recipe(C,((i,Q),))
    for i,j in combinations(range(len(C)),2):
        for a in range(1,Q):yield recipe(C,((i,a),(j,Q-a)))
    for i,j,k in combinations(range(len(C)),3):
        for a in range(1,Q-1):
            for b in range(1,Q-a):
                yield recipe(C,((i,a),(j,b),(k,Q-a-b)))
def clamp(z,l,u):return max(l,min(z,u))

def spread(a):
    return sum(((a>>i)&1)<<(3*i) for i in range(B))
SP=[spread(k) for k in range(1<<B)]

def bucket(p,low,shift):
    u=[(p[i]-low[i])>>shift[i] for i in range(3)]
    assert all(0<=v<1<<B for v in u)
    return SP[u[0]]|(SP[u[1]]<<1)|(SP[u[2]]<<2)

class Watch:
    def __init__(self,eligible=None):
        self.eligible=eligible
        self.charge=0
    def tick(self):
        self.charge+=1
        if self.eligible is not None and self.charge>self.eligible:
            raise InterruptedError

class Grid:
    """Sparse dict metadata for small tests; count/scatter use the fixed complete leaf array."""
    def __init__(self,C,items,watch=None):
        w=Watch() if watch is None else watch
        low=tuple(Q*min(c[j] for c in C) for j in range(3))
        hi=tuple(Q*max(c[j] for c in C) for j in range(3))
        shift=tuple(max(0,(b-a).bit_length()-B) for a,b in zip(low,hi,strict=True))
        size=[0]*LEAVES;where=[];leaf={}
        for p,k in items:
            w.tick();i=bucket(p,low,shift)
            where.append(i);size[i]+=1
            a,b,t=leaf.get(i,(p,p,k))
            leaf[i]=(tuple(min(u,v) for u,v in zip(a,p)),
                     tuple(max(u,v) for u,v in zip(b,p)),min(t,k))
        first=[0]
        for r in size:
            w.tick();first.append(first[-1]+r)
        need=first[:-1].copy()
        points=[None]*len(items)
        for i,p in zip(where,items,strict=True):
            w.tick();points[need[i]]=p;need[i]+=1
        assert first[-1]==len(items) and need==first[1:]
        self.points=points;self.first=first;self.layers=[{} for _ in range(B)]+[leaf]
        self.child=[{} for _ in range(B)]
        for lev in range(B-1,-1,-1):
            for i,(a,b,t) in self.layers[lev+1].items():
                w.tick();j=i>>3;parent=self.layers[lev]
                l,h,k=parent.get(j,(a,b,t))
                parent[j]=(tuple(min(x,y) for x,y in zip(l,a)),
                           tuple(max(x,y) for x,y in zip(h,b)),min(k,t))
                self.child[lev][j]=self.child[lev].get(j,0)|(1<<(i&7))
        self.pure=[(tuple(Q*x for x in p),key(((i,Q),))) for i,p in enumerate(C)]
        self.build_steps=w.charge
    def choose(self,x,watch=None):
        w=Watch() if watch is None else watch
        x=tuple(v*Q for v in x)
        best=min((dist(x,p),k) for p,k in self.pure)
        stats=Counter()
        def box(lev,i):
            a,b,k=self.layers[lev][i]
            return dist(x,tuple(clamp(o,l,u) for o,l,u in zip(x,a,b))),k
        def search(lev,i,lower):
            nonlocal best
            w.tick();stats['boxes']+=1
            if lower>=best:
                stats['bound_prunes']+=1
                return
            a,b,k=self.layers[lev][i]
            if a==b:
                stats['coincident']+=1
                best=min(best,(dist(x,a),k));return
            if lev==B:
                stats['leaves']+=1
                for z in range(self.first[i],self.first[i+1]):
                    w.tick();stats['point_offers']+=1
                    p,k=self.points[z]
                    best=min(best,(dist(x,p),k))
                return
            mask=self.child[lev][i]
            can=[]
            for j in range(8):
                if mask>>j&1:
                    p=(i<<3)|j
                    lo=box(lev+1,p)
                    if lo<best:can.append((lo,p))
            for lo,p in sorted(can):search(lev+1,p,lo)
        search(0,0,box(0,0))
        return best,stats

def brute(C,items,x):
    t=tuple(Q*a for a in x)
    return min((dist(t,p),k) for p,k in items)

def line(y,u,x,lo,hi,tie_hi):
    v=tuple(a-b for a,b in zip(y,x))
    den=sum(a*a for a in u)
    num=-sum(a*b for a,b in zip(v,u))
    if den==0:return hi if tie_hi else lo
    f,r=divmod(num,den)
    n=f+(2*r>den or (2*r==den and tie_hi))
    return clamp(n,lo,hi)

def project(C,x):
    J=range(len(C));T=tuple(a*Q for a in x)
    best=min((dist(T,tuple(c*Q for c in C[i])),key(((i,Q),))) for i in J)
    c=0
    for i,j in combinations(J,2):
        # A larger w_j means a smaller first weight.
        y=tuple(Q*a for a in C[i]);u=tuple(b-a for a,b in zip(C[i],C[j]))
        b=line(y,u,T,1,Q-1,True)
        p,k=recipe(C,((i,Q-b),(j,b)))
        best=min(best,(dist(T,p),k));c+=1
    for i,j,k in combinations(J,3):
        u=tuple(a-b for a,b in zip(C[j],C[k]))
        for a in range(1,Q-1):
            y=tuple(a*b+(Q-a)*d for b,d in zip(C[i],C[k]))
            # Fixed first weight; prefer a smaller middle weight on an exact tie.
            b=line(y,u,T,1,Q-a-1,False)
            p,z=recipe(C,((i,a),(j,b),(k,Q-a-b)))
            best=min(best,(dist(T,p),z));c+=1
    return best,c

def main():
    a=(0,0,0);b=(100000,0,0);c=(0,100000,0);d=(0,0,100000)
    r=random.Random(0x160B105)
    near=[(50000+i,50000+2*i,50000+(5*i)%31) for i in range(6)]
    cases=[
        ('segment-tie',[a,b,a,b],[(50000,0,0),(3125,0,0),(100000,0,0)]),
        ('tetra-centre',[a,b,c,d],[(25000,25000,25000),(0,0,0),(50000,50000,0)]),
        ('narrow-span',near,near[:3]+[(49999,50003,50001)]),
        ('collinear',[(i*17000,100000-i*17000,33333) for i in range(6)],[(11250,3125,33333)]),
        ('duplicated-tetra',[a,b,a,c,d,b],[(50000,0,0),(25000,25000,25000)]),
        ('general-10',[tuple(r.randrange(100001) for k in range(3)) for j in range(10)],[]),
        ('all-coincident-20',[(55555,55555,55555)]*20,[(0,0,0),(55555,55555,55555),(66666,44444,22222)]),
        ('general-20',[tuple(r.randrange(100001) for k in range(3)) for j in range(20)],[]),
    ]
    log=[]
    for name,C,x in cases:
        if len(C)<=10:
            x=x+[tuple(r.randrange(100001) for k in range(3)) for j in range(10)]
        if not x:x=[(50000,50000,50000),(40000,70000,60000),(64000,34000,12000)]
        items=list(basis(C));g=Grid(C,items)
        st=Counter();linear=0
        for z in x:
            ans,seen=g.choose(z);ref=brute(C,items,z);alt,n=project(C,z)
            assert ans==ref==alt and sum(w for _,w in unpack(ans[1]))==Q
            st.update(seen);linear+=n
        if name=='all-coincident-20':assert st['point_offers']==0
        log.append(dict(case=name,K=len(C),mesh=len(items),queries=len(x),boxes=st['boxes'],
            full_leaf_point_offers=st['point_offers'],projection_lines=linear,build_steps=g.build_steps,
            leaves_occupied=len(g.layers[-1]),verified_equal=True))
    try:Grid([a,b,c],list(basis([a,b,c])),Watch(17))
    except InterruptedError:construction_cancel=True
    else:raise AssertionError('expected cancellation')
    try:Grid([a,b,c],list(basis([a,b,c]))).choose((12000,18000,20000),Watch(0))
    except InterruptedError:query_cancel=True
    else:raise AssertionError('expected cancellation')
    print(json.dumps(dict(synthetic=log,construction_cancel=construction_cancel,query_cancel=query_cancel,
                      actual_wall_time_comparison=False,real_cases=False),indent=2))
if __name__=='__main__':main()
