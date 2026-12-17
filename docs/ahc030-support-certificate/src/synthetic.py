#!/usr/bin/env python3
from certificate import *
import random
def one(F,obs,trial=None):
    h=prepare(F,obs);d,S=denominator(h,Work(1_000_000))
    if trial is not None:S=trial
    real,N,exact,C=brute(F,obs,S)
    assert real==d
    nbits=S.bit_length()
    p=restricted(h,~S,Work(1_000_000))
    qs=[count_group(g,Work(1_000_000))[0] for g in p.groups];z=math.prod(qs)
    assert z==N and exact<=N
    req0=required(p,S,False);req=required(p,S,True)
    if N==0:
        assert count_or(p,0,req,Work(1_000_000))==(0,0)
        assert count_dfs(p,0,req,Work(1_000_000))==(0,0)
        return 0,0,0,False,False,False
    lo,hi,H,k=inclusion(p,N,req,Work(1_000_000),len(req),qs)
    assert lo==hi==exact and (k==len(req) or lo==hi)
    lo2,hi2,H2,_=inclusion(p,N,req0,Work(1_000_000),len(req0),qs)
    assert lo2==hi2==exact
    assert all(a<=b for a,b in zip(H[1::2],H[3::2]))
    assert all(a>=b for a,b in zip(H[0::2],H[2::2]))
    # Direct per-world binomial partial sum validates every actually completed degree,
    # not merely the resulting confidence envelope from the same recurrence.
    for k,cnt in enumerate(H):
        x=0;need=sum(1<<i for i in req)
        for A,n in C.items():
            if A&~S:continue
            h0=(need&~A).bit_count()
            x+=n*sum((-1)**j*math.comb(h0,j) for j in range(min(k,h0)+1))
        assert x==cnt and (exact<=cnt if k%2==0 else cnt<=exact)
    assert count_or(p,N,req,Work(1_000_000))==(exact,exact)
    assert count_dfs(p,N,req,Work(1_000_000))==(exact,exact)
    caps=[0,1,4,23,100]
    for b in caps:
        X=inclusion(p,N,req,Work(b),3,qs)
        a,c=count_or(p,N,req,Work(b))
        e,f=count_dfs(p,N,req,Work(b))
        assert X[0]<=exact<=X[1] and a<=exact<=c and e<=exact<=f
    return len(req0),len(req),len(H),True,bool(N<d),bool(0<exact<d)

def main():
    g=random.Random(5151030)
    regs=none=mid=outside=removed=orders=0
    for k in range(320):
        m=g.randint(2,5);cells=g.randint(4,10)
        p=[[g.randrange(1,1<<cells) for _ in range(g.randint(2,6))] for __ in range(m)]
        x=[g.choice(a) for a in p]
        obs={i:sum((z>>i)&1 for z in x) for i in g.sample(range(cells),g.randint(0,4))}
        SS=g.randint(0,(1<<cells)-1) if k%4==0 else None
        full,need,o,exists,filtered,nontrivial=one(p,obs,SS)
        removed+=full-need;orders+=o;regs+=exists;none+=not exists;outside+=filtered;mid+=nontrivial
    # Identical labels/placement rows are not uniformly distributed over unique support.
    h=prepare([[1,1,2],[4]],{})
    den,S=denominator(h,Work(1000))
    assert den==3 and S==5
    # Exact counts bigger than uint64; all field labels stay distinct.
    h=prepare([[1]*32+[2]*32 for _ in range(10)],{})
    den,S=denominator(h,Work(10000))
    assert den==2**60
    h=prepare([[1]*64+[2]*64 for _ in range(14)],{})
    den,S=denominator(h,Work(10000))
    assert den==2**98
    q=Work(10000);x=restricted(h,~S,q);N=count(x,q)
    assert N==2**84
    # Event dominance: occurrence set of bit 0 is a subset of bit 1.
    h=prepare([[3,2,4],[8,8]],{})
    did,S=denominator(h,Work(1000))
    x=restricted(h,~15,Work(1000))
    assert required(x,15,False)==[0,1,2] and required(x,15,True)==[0,2]
    assert one([[1,1],[2]],{},2)[3]==False
    # Components merge through two nonzero dig sums; verify carries cannot alias across lanes.
    assert one([[1,2],[1,2],[1,2],[1,2]],{0:2,1:2})[3]
    # Degree-1 may be negative; odd/parity intervals remain sound until convergence.
    assert one([[1,2,4],[1,2,4],[1,2,4]],{},7)[3]
    print(f'320 random exact worlds; outside nonempty {regs}, empty {none}, nontrivial {mid}, outside filtering active {outside}; {orders} completed degrees/zero-order; dominance removed {removed} cells; 5 caps x {regs} safe; 2^98 exact labeled counts')
if __name__=='__main__':main()
