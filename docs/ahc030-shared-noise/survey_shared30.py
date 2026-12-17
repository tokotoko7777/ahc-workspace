#!/usr/bin/env python3
"""AHC030 common-mode survey pair: public-only opportunity audit and exact tiny response trees."""
import argparse, collections, functools, hashlib, itertools, json, math
from pathlib import Path

def bits(x):
    while x:
        b=x&-x;x^=b
        yield b.bit_length()-1

def pub_read(f):
    x=iter(f.read_text().split())
    n,m,eps=int(next(x)),int(next(x)),float(next(x))
    places=[];cover=[]
    for _ in range(m):
        d=int(next(x));p=[(int(next(x)),int(next(x))) for _ in range(d)]
        v=[];c=[0]*(n*n)
        H=max(a for a,b in p)+1;W=max(b for a,b in p)+1
        for y in range(n-H+1):
            for z in range(n-W+1):
                for a,b in p:c[(y+a)*n+z+b]|=1<<len(v)
                v.append(sum(1<<((y+a)*n+z+b) for a,b in p))
        places.append(v);cover.append(c)
    nt=int(next(x));tape=[(int(next(x)),int(next(x))) for _ in range(nt)]
    return n,m,eps,places,cover,tape

def propagate(full,cover,obs):
    allowed=list(full)
    while True:
        changed=False
        for v,x in obs:
            hit=[a&c[v] for a,c in zip(allowed,cover)]
            lo=sum(a==b for a,b in zip(allowed,hit));hi=sum(h!=0 for h in hit)
            assert lo<=x<=hi
            if lo==hi or x not in (lo,hi):continue
            for i,(a,b) in enumerate(zip(allowed,hit)):
                if b and b!=a:
                    r=b if x==hi else a^b
                    assert r
                    allowed[i]=r;changed=True
        if not changed:return allowed

def spread(a,b,norm):
    w=norm.bit_count()
    A=(a&~b&norm).bit_count();B=(b&~a&norm).bit_count()
    return (A+B)/w-((A-B)/w)**2

def qa_pair(field,n,allowed,cover,seen):
    active=[i for i in range(len(allowed)) if i!=field and allowed[i].bit_count()>1]
    if not active:return None
    buckets=collections.defaultdict(list)
    q=allowed[field]
    for v in range(n*n):
        if v in seen:continue
        c=q&cover[field][v]
        if c in (0,q):continue
        vec=[]
        for i in active:
            c=cover[i][v]&allowed[i];vec.append(0 if c==allowed[i] else c)
        if any(vec):buckets[tuple(vec)].append(v)
    best=None
    for cells in buckets.values():
        if len(cells)<2:continue
        for x,y in itertools.combinations(cells,2):
            v=spread(cover[field][x],cover[field][y],q)
            if v<=1e-15:continue
            cand=(v,-x,-y)
            if best is None or cand>best:best=cand
    if best is None:return None
    x,y=-best[1],-best[2]
    for i in active:
        u=allowed[i]
        a=cover[i][x]&u;b=cover[i][y]&u
        assert a==b or a in (0,u) and b in (0,u)
    return (best[0],(x,),(y,))

def profiles(a,b,full):
    u=a|b;v=a&b
    return (0,0) if v==full else (v,0) if u==full else (u,v)

def candidate_contrast(bitsA,bitsB,positions):
    c=collections.Counter((v&bitsA).bit_count()-(v&bitsB).bit_count() for v in positions)
    M=sum(c.values());s=sum(r*w for r,w in c.items());ss=sum(r*r*w for r,w in c.items())
    return ss/M-(s/M)**2

def disjoint_doubles(field,n,allowed,cover,positions,seen,cap=26):
    active=[i for i in range(len(allowed)) if i!=field and allowed[i].bit_count()>1]
    if not active:return None
    q=allowed[field];W=q.bit_count()
    def rank(v):
        c=(q&cover[field][v]).bit_count()
        return (-c*(W-c),v)
    cells=tuple(sorted((v for v in range(n*n) if v not in seen),key=rank)[:cap])
    buckets=collections.defaultdict(list)
    upos=[positions[field][i] for i in bits(q)]
    best=None
    for a,b in itertools.combinations(cells,2):
        v=tuple(profiles(cover[i][a]&allowed[i],cover[i][b]&allowed[i],allowed[i]) for i in active)
        if not any(c|d for c,d in v):continue
        for x,y in buckets[v]:
            if a in (x,y) or b in (x,y):continue
            z=candidate_contrast((1<<a)|(1<<b),(1<<x)|(1<<y),upos)
            if z<=1e-15:continue
            rank0=(z,(a,b),(x,y))
            if best is None or rank0>best:best=rank0
        if len(buckets[v])<8:buckets[v].append((a,b))
    if best is not None:
        _,A,B=best;a=sum(1<<v for v in A);b=sum(1<<v for v in B)
        assert all(len({(positions[j][i]&a).bit_count()-(positions[j][i]&b).bit_count()
                        for i in bits(allowed[j])})==1 for j in active)
    return best

def one_shadow(public):
    n,m,eps,P,C,T=pub_read(public);base=[(1<<len(p))-1 for p in P];rows=[]
    for k in (0,4,8,16,32,64):
        if k>len(T):continue
        obs=T[:k];covered={i for i,v in obs};a=propagate(base,C,obs)
        qual=[f for f in range(m) if a[f].bit_count()>1]
        one=[];doubles=[]
        for f in qual:
            q=qa_pair(f,n,a,C,covered)
            if q:one.append((f,*q))
            q2=disjoint_doubles(f,n,a,C,P,covered)
            if q2:doubles.append((f,*q2))
        example=sorted(one+doubles,key=lambda z:(-z[1],z[0],z[2]))[:2]
        rows.append(dict(digs=k,fields=m,uncertain=len(qual),single_fields=len(one),double_fields=len(doubles),
                         field_sizes=[x.bit_count() for x in a],best=example))
    return dict(name=public.parent.name,case=public.stem,n=n,m=m,eps=eps,total_digs=len(T),
                public_sha=hashlib.sha256(public.read_bytes()).hexdigest(),rows=rows)

def normal(mu,sd,R):
    # Include any observations above R as one explicit probability bin, not an unreported omission.
    sq=sd*math.sqrt(2)
    def cdf(z):return .5*math.erfc((mu-z)/sq)
    def surv(z):return .5*math.erfc((z-mu)/sq)
    a=[cdf(.5)]
    for z in range(1,R+1):
        lo=z-.5;hi=z+.5
        a.append(max(0.,surv(lo)-surv(hi) if lo>=mu else cdf(hi)-cdf(lo)))
    a.append(surv(R+.5))
    assert abs(sum(a)-1)<2e-14
    return a

def response_pair(A,B,P):
    out=[]
    for a in range(len(A[0])):
        for b in range(len(B[0])):
            w=tuple(P[i]*A[i][a]*B[i][b] for i in range(len(P)))
            if sum(w)>1e-35:out.append(((a,b),w))
    assert abs(sum(sum(w) for k,w in out)-sum(P))<2e-13
    return out

def bayes_acc(rows,label):
    total=0.
    for l,w in rows:
        group=collections.defaultdict(float)
        for z,v in zip(label,w):group[z]+=v
        total+=max(group.values())
    return total

def false_independent_acc(rows,label,A,B,P):
    gl=set(label);q=sum(P)
    pa={c:[sum(P[i]*A[i][y] for i in range(len(P)) if label[i]==c) for y in range(len(A[0]))]
        for c in gl}
    pb={c:[sum(P[i]*B[i][y] for i in range(len(P)) if label[i]==c) for y in range(len(B[0]))]
        for c in gl}
    p={c:sum(P[i] for i in range(len(P)) if label[i]==c) for c in gl}
    ans=0.
    for (a,b),truth in rows:
        g=max(sorted(gl),key=lambda c:pa[c][a]*pb[c][b]/p[c])
        ans+=sum(truth[i] for i in range(len(P)) if label[i]==g)
    return ans

def assess(w,latent,feasible=None):
    # One possible failed answer, then a valid optimal decision tree of exact digs.
    # Scores are unnormalized expected remaining cost. Returning mass*(choice) avoids rescaling tails.
    D,classes=latent
    poly=[sum(1<<i for i,x in enumerate(classes) if x==g) for g in sorted(set(classes))]
    @functools.lru_cache(None)
    def mass(mask):return sum(w[i] for i in bits(mask))
    @functools.lru_cache(None)
    def rest(mask):
        if not mask or any(mask&x==mask for x in poly):return 0.
        vv=1e30
        for a in D:
            split=[x&mask for x in a if x&mask]
            if len(split)<2:continue
            vv=min(vv,mass(mask)+sum(rest(x) for x in split))
        assert vv<1e29
        return vv
    full=(1<<len(w))-1 if feasible is None else feasible
    assert all(x==0. for i,x in enumerate(w) if not (full>>i&1))
    baseline=rest(full)
    # If a tail event rescaled to zero in floating arithmetic, it is never treated as hard evidence.
    score=min([baseline]+[mass(full&~g)+rest(full&~g) for g in poly if full&g])
    return score,baseline

def hard_part(g,positions):
    rows=set()
    for v in range(g*g):
        z=collections.defaultdict(int)
        for i,path in enumerate(positions):
            z[sum(m>>v&1 for m in path)]|=1<<i
        if len(z)>1:rows.add(tuple(sorted(z.values())))
    from functools import reduce
    return sorted(rows),[reduce(lambda a,b:a|b,x,0) for x in positions]

def exact_case(n,worlds,P,A,B,eps,hard_nuisance=None):
    label=[i for v,i in worlds]
    positions=[v for v,i in worlds];qsize=A.bit_count();kB=B.bit_count()
    assert qsize==kB and qsize>=2
    c=1/math.sqrt(qsize);sd=math.sqrt(qsize*eps*(1-eps))
    mul=1-2*eps
    S=(A,B)
    mus=[[qsize*eps+mul*sum((x&q).bit_count() for x in p) for p in positions] for q in S]
    R=int(max(max(x) for x in mus)+12*sd+3)
    chan=[[normal(mu,sd,R) for mu in aa] for aa in mus]
    hard=hard_part(n,positions)
    paths={}
    for i,j in [(0,0),(0,1),(1,1)]:
        H=response_pair(chan[i],chan[j],P)
        paired=sum(assess(w,hard)[0] for _,w in H)
        second=0.;expected=0.
        grouped=collections.defaultdict(list)
        for (a,b),w in H:grouped[a].append(w)
        for a,x in grouped.items():
            prior=tuple(P[z]*chan[i][z][a] for z in range(len(P)))
            ms=sum(prior)
            remain=assess(prior,hard)[0]
            buy=c*ms+sum(assess(w,hard)[0] for w in x)
            if buy<remain:second+=ms;expected+=buy
            else:expected+=remain
        paths[('A','B')[i]+('A','B')[j]]=dict(
          target_accuracy=bayes_acc(H,label),support_accuracy=bayes_acc(H,hard[1]),
          false_independent_accuracy=false_independent_acc(H,label,chan[i],chan[j],P),
          paid_expected=2*c+paired,early_cost=c+expected,early_expected_queries=1+second)
    art=dict(eps=eps,k=qsize,dist=[tuple(round((mu-qsize*eps)/mul) for mu in y) for y in mus],
             costs=paths,hard_alone=assess(tuple(P),hard)[1],
             guessing_then_hard=assess(tuple(P),hard)[0],each_query=c)
    if hard_nuisance is not None:
        eps0=hard_nuisance
        # Legal exact dig first. Its count is used as solid evidence, not an "oracle truth" at choice.
        by=collections.defaultdict(int)
        for i,x in enumerate(positions):by[sum(z>>eps0&1 for z in x)]|=1<<i
        val=1.
        for q in by.values():
            W=tuple(x if q>>i&1 else 0. for i,x in enumerate(P))
            tail0=assess(W,hard,q)[0]
            v0=[assess(tuple(W[i]*p[i][a] for i in range(len(P))),hard,q)[0]
                for p in chan for a in range(R+2)]
            tail1=sum(v0[:R+2])+sum(W)*c
            tail2=sum(v0[R+2:])+sum(W)*c
            val+=min(tail0,tail1,tail2)
        art['dig_then_optional_same_query_and_finish']=val
    return art

def synthetic():
    n=10
    def rect(y,x,h,w):return sum(1<<((y+a)*n+x+b) for a in range(h) for b in range(w))
    A,B=rect(1,1,2,2),rect(1,3,2,2)
    T=(A,B);U=(rect(6,1,2,4),rect(1,1,2,4))
    worlds=[((T[i],U[j]),i) for i,j in itertools.product(range(2),repeat=2)]
    assert all((z&A).bit_count()==(z&B).bit_count() for z in U)
    assert (U[0]&A).bit_count()!=(U[1]&A).bit_count()
    x=[]
    for eps in [0.01,0.06,0.12,0.20]:
        val=exact_case(n,worlds,[.25]*4,A,B,eps,hard_nuisance=6*n+1)
        assert val['dist']==[(4,8,0,4),(0,4,4,8)]
        best=max(val['costs']['AA']['target_accuracy'],val['costs']['BB']['target_accuracy'])
        assert val['costs']['AB']['target_accuracy']>best
        assert best<=.750000000001
        x.append(val)
    return x

def main():
    p=argparse.ArgumentParser();p.add_argument('--data',type=Path)
    p.add_argument('--cases',type=int,default=8)
    p.add_argument('--no-unit',action='store_true')
    a=p.parse_args()
    if not a.no_unit:print(json.dumps(dict(synthetic=synthetic()),separators=(',',':')),flush=True)
    if a.data:
        paths=[]
        for g,k in [('tape-factor-natural',a.cases),('tape-factor-high18',min(4,a.cases)),('tape-shape-small2',min(4,a.cases)),('tape-shape-small3',min(4,a.cases))]:
            paths+=sorted((a.data/'run'/g).glob('*.0.pub'))[:k]
        for f in paths:print(json.dumps(one_shadow(f),separators=(',',':')),flush=True)
if __name__=='__main__': main()
