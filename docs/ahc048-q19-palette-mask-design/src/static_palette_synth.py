#!/usr/bin/env python3
"""Synthetic-only static-palette queries and exact material checks. No case inputs."""
from collections import Counter
from itertools import combinations, product
from math import isqrt, comb
import json
import random

def supports(k,r):
    return combinations(range(k),r)

def weighted(q,k):
    for c in range(k):yield ((c,q),)
    for m in (2,3):
        for s in supports(k,m):
            for cuts in combinations(range(1,q),m-1):
                yield tuple(zip(s,(b-a for a,b in zip((0,*cuts),(*cuts,q),strict=True)),strict=True))

def mask(row):
    return 0 if len(row)==1 else sum(1<<c for c,w in row)

def key(row):
    return len(row),row

def sqdist(a,b):
    return sum((x-y)**2 for x,y in zip(a,b,strict=True))

def mixed(raw,row):
    return tuple(sum(raw[c][j]*w for c,w in row) for j in range(3))

def goal(g,q):
    return tuple(q*v for v in g)

def sq(q,raw,g,r):
    return sqdist(goal(g,q),mixed(raw,r))

def ranked(q,raw,g,rows):
    return sorted((sq(q,raw,g,x),key(x),x)for x in rows)

def closest_positive(a,b,total,target,prior):
    # a*x + b*(total-x) + prior, 1<=x<total; first/second labels are sorted.
    d=tuple(x-y for x,y in zip(a,b,strict=True))
    res=tuple(t-p-total*y for t,p,y in zip(target,prior,b,strict=True))
    A=sum(x*x for x in d);B=sum(x*y for x,y in zip(res,d,strict=True))
    if not A:return (1,)
    u=B//A
    return tuple(sorted({min(total-1,max(1,z))for z in (u,u+1)}))

def exact_support_leaders(q,raw,g):
    k=len(raw);target=goal(g,q)
    for c in range(k):yield ((c,q),)
    for a,b in supports(k,2):
        cand=(((a,w),(b,q-w))for w in closest_positive(raw[a],raw[b],q,target,(0,0,0)))
        yield min(cand,key=lambda x:(sq(q,raw,g,x),key(x)))
    for a,b,c in supports(k,3):
        best=None
        for u in range(1,q-1):
            before=tuple(u*v for v in raw[a])
            for v in closest_positive(raw[b],raw[c],q-u,target,before):
                x=((a,u),(b,v),(c,q-u-v))
                v0=sq(q,raw,g,x),key(x),x
                if best is None or v0<best:best=v0
        yield best[2]

def banlist(k,d):
    return [sum(1<<c for c in xs)for xs in combinations(range(k),d)]

def winners(k,d,ordered):
    B=banlist(k,d)
    calls={}
    def oracle(F):
        if F in calls:return
        best=next(r for r in ordered if not mask(r[2])&F)
        calls[F]=best
        if F.bit_count()>=d:return
        S=mask(best[2])
        while S:
            bit=S&-S
            oracle(F|bit);S^=bit
    oracle(0)
    bests=sorted(set(calls.values()))
    pending=(1<<len(B))-1;row=[None]*len(B)
    comp={}
    for r in bests:
        S=mask(r[2])
        if S not in comp:
            comp[S]=sum(1<<i for i,b in enumerate(B)if not b&S)
        new=pending&comp[S];pending^=new
        while new:
            bit=new&-new;row[bit.bit_length()-1]=r
            new^=bit
    assert not pending
    for i,b in enumerate(B):
        F=0;candidate=calls[F]
        while (v:=mask(candidate[2])&b):
            F|=v&-v
            candidate=calls[F]
        assert row[i]==candidate
    assert len(calls)<=sum(3**i for i in range(d+1))
    return B,row,len(calls),len(bests)

def material(q,k,tape):
    r=[0]*k;u=[0]*k; p=0; V=0; pure=0; Vm=0;chunks=0
    for x in tape:
        start=sum(z>0 for z in r)
        if len(x)==1:
            pure+=1;V+=1;p=max(p,start);continue
        need=sum(w>r[c] for c,w in x);p=max(p,start+need)
        for c,w in x:
            u[c]+=w
            chunks+=1+(0<r[c]<w)
            if w>r[c]:r[c]+=q;Vm+=1;V+=1
            r[c]-=w
    F=sum(x//q for x in u)
    assert (r,V,Vm)==([(-x)%q for x in u],pure+sum((x+q-1)//q for x in u),sum((x+q-1)//q for x in u))
    assert sum(r)==q*(V-len(tape))
    return dict(r=r,V=V,Vm=Vm,used=u,P=p,chunks=chunks,F=F)

def colour_round(q,square):
    # Strict upper endpoint if any root is irrational. Stop only with a certificate.
    for power in (0,3,6,9,12,18,24):
        A=10**power;den=A*10*q
        x=[n*A*A for n in square];v=[isqrt(n)for n in x]
        lo=sum(v);non=sum(a*a!=b for a,b in zip(v,x,strict=True))
        hi=lo+non
        a=(2*lo+den)//(2*den)
        b=(2*hi+den-int(bool(non)))//(2*den)
        if a==b:return a
    raise AssertionError('uncertified synthetic rounding')

def absolute(q,raw,goals,tape,D):
    m=material(q,len(raw),tape)
    E=colour_round(q,[sq(q,raw,g,r)for g,r in zip(goals,tape,strict=True)])
    fee=D*(m['V']-len(tape))
    return dict(score=1+E+fee,E_round=E,fee=fee,V=m['V'],rem=m['r'],P=m['P'])

def full_toy_tests():
    rng=random.Random(173194)
    counts=Counter();cost_checks=0;maxq=Counter()
    for u in range(52):
        k=5+u%3;Q=3+u%5;d=2+u%2
        C=[tuple(rng.randrange(13)*23 for _ in range(3))for i in range(k)]
        if u%5==0:C[1]=C[0]
        all_rows=list(weighted(Q,k))
        all_goals=[]; per_mask={}
        for gnum in range(3):
            row=rng.choice(all_rows);h=mixed(C,row)
            g=tuple(max(0,v//Q+rng.randrange(-1,2))for v in h)
            all_goals.append(g)
            reference=ranked(Q,C,g,all_rows)
            leaders=ranked(Q,C,g,exact_support_leaders(Q,C,g))
            # Check the per-support projection separately, including all duplicate-coordinate tie cases.
            lead0={}
            for r in reference:lead0.setdefault(tuple(c for c,w in r[2]),r)
            assert sorted(lead0.values())==leaders
            masks,a,n,w=winners(k,d,leaders)
            direct=[next(r for r in reference if not mask(r[2])&b)for b in masks]
            assert a==direct
            for b,v in zip(masks,a,strict=True):per_mask.setdefault(b,[]).append(v[2])
            counts['targets']+=1;counts['mask_rows']+=len(masks)
            counts['queries']+=n;maxq[str(d)]=max(maxq[str(d)],n)
            counts['pure_root']+=not mask(reference[0][2])
            counts['multiple_candidates']+=w>1
            if not mask(reference[0][2]):assert n==w==1
        for b,tape in per_mask.items():
            m=material(Q,k,tape)
            assert m['P']<=k-d+3
            assert m['V']-len(tape)<=(k-d)*(Q-1)//Q
            v=absolute(Q,C,all_goals,tape,100)
            assert v['fee']==100*(m['V']-len(tape))
            cost_checks+=1
    assert counts['pure_root']>0 and counts['multiple_candidates']>0
    return dict(counts=counts,max_queries=maxq,complete_mask_tapes_material_checked=cost_checks)

def highk_mask_tests():
    out={}
    for k,d in ((19,2),(20,3)):
        q=19; raw=[(0,0,0),(7601,0,0)]+[(19000,0,0)]*(k-2)
        g=(10000,0,0)
        x=ranked(q,raw,g,exact_support_leaders(q,raw,g))
        b,a,queries,w=winners(k,d,x)
        forbidden=(1<<0)+(1<<3)+(int(d==3)<<4)
        i=b.index(forbidden)
        assert all(mask(y[2])&forbidden for y in x[:128])
        assert a[i][0]==15**2 and a[i][2]==((1,15),(2,4))
        qpure=next(y for y in x if len(y[2])==1)
        assert qpure[0]>a[i][0]
        expected=[next(y for y in x if not mask(y[2])&B) for B in b]
        # Analytic independent score: c0 plus an upper alias reaches target exactly.
        assert all(v[0]==(0 if not B&1 else (15**2 if not B&2 else (q*(10000-7601))**2))
                   for B,v in zip(b,a,strict=True))
        assert a==expected and len(a)==comb(k,d)
        out[str(k)]=dict(masks=len(a),queries=queries,representatives=w,
                         distinct_support_leaders=len(x),misleading_prefix=128,
                         exact_candidate_count=k+comb(k,2)*(q-1)+comb(k,3)*comb(q-1,2))
    q=19;raw=[(0,0,0),(19000,0,0),(0,0,0)]
    g=(10000,0,0);x=ranked(q,raw,g,weighted(q,len(raw))); seen={}
    for y in x:seen.setdefault(mixed(raw,y[2]),y)
    B=1
    full=next(y for y in x if not mask(y[2])&B)
    collapsed=next(y for y in x if seen[mixed(raw,y[2])]==y and not mask(y[2])&B)
    assert full[0]==0 and full[2]==((1,10),(2,9)) and collapsed[0]>0
    out['bad_coord_dedup']=dict(full_row=full[2],full_squared=full[0],collapsed_squared=collapsed[0])
    return out

def mask_fee_reversal():
    q=19;k=20
    C=[(0,0,0),(19000,0,0),(20000,0,0)]+[(0,100000,100000)]*17
    G=[(9999,0,0),(10001,0,0)]
    Al=[2,18,19];Bl=[1,18,19]
    def best(mask0):
        B=sum(1<<c for c in mask0)
        return [next(z[2] for z in ranked(q,C,g,exact_support_leaders(q,C,g))if not mask(z[2])&B)for g in G]
    a,b=best(Al),best(Bl)
    x,y=absolute(q,C,G,a,200),absolute(q,C,G,b,200)
    assert x['E_round']==0 and y['E_round']==105 and x['score']==201 and y['score']==106
    return dict(A=x,B=y,A_tape=a,B_tape=b)

def frequency_counterexample():
    rng=random.Random(1719);q=7;k=5;d=2
    seq=list(weighted(q,k))
    for t in range(100):
        C=[(x,0,0)for x in sorted(rng.sample(range(100,2000),k))]
        G=[(rng.randrange(C[0][0],C[-1][0]),0,0)for j in range(8)]
        z=[ranked(q,C,g,seq)for g in G]; n=[0]*k;u=[0]*k
        for q0 in z:
            r=q0[0][2]
            if len(r)>1:
                for c,w in r:n[c]+=1;u[c]+=w
        A=sum(1<<c for c in sorted(range(k),key=lambda c:(n[c],u[c],c))[:d])
        def eno(b):
            return sum(isqrt(next(x[0] for x in y if not mask(x[2])&b))for y in z)
        best=min(banlist(k,d),key=lambda b:(eno(b),b))
        if eno(best)<eno(A):
            return dict(raw=C,goals=G,freq=n,units=u,A_omitted=[c for c in range(k)if A>>c&1],
                        global_ban=[c for c in range(k)if best>>c&1],
                        sum_raw_norm_A=eno(A),sum_raw_norm_best=eno(best))
    raise AssertionError('no frequency counterexample')

def terminal_pair_dp(q,raw,goals,menu,base,ab,price):
    k=len(raw);a,b=ab; H=len(menu)
    ref=material(q,k,base)
    outside=sum(q0 for c,q0 in enumerate(ref['r'])if c not in ab)
    kept={0:(0,())}
    for g,t,r in zip(goals,menu,base,strict=True):
        a0=dict(r).get(a,0);new={}
        for d,(e,tr) in kept.items():
            for x in t:
                v=sq(q,raw,g,x);sigma=isqrt(v);assert v==sigma*sigma
                s=(d+dict(x).get(a,0)-a0)%q
                candidate=(e+sigma,(*tr,x))
                if s not in new or (candidate[0],tuple(map(key,candidate[1])))<(new[s][0],tuple(map(key,new[s][1]))):
                    new[s]=candidate
        kept=new
    opt=None
    for d,(e,tr) in kept.items():
        s=outside+(-ref['used'][a]-d)%q+(-ref['used'][b]+d)%q
        assert s%q==0
        cost=1+price*(s//q)+(2*e+10*q)//(20*q)
        assert cost==absolute(q,raw,goals,tr,price)['score']
        y=cost,e,tuple(map(key,tr)),tr
        if opt is None or y<opt:opt=y
    return opt

def pair_tests():
    rng=random.Random(19019); n=0
    for i in range(80):
        q=4+(i%4);k=3
        raw=[(rng.randrange(2000),0,0)for c in range(k)]
        goals=[(rng.randrange(2000),0,0)for t in range(4)]
        menus=[]
        for t in range(4):
            out=rng.randrange(q-1)
            # Last fixed colour can have zero or positive mass; always mix both edited colours.
            menus.append([((0,a),(1,q-out-a))+(((2,out),)if out else ())
                          for a in range(1,q-out)])
        base=[rng.choice(t)for t in menus]; price=100+i
        new=terminal_pair_dp(q,raw,goals,menus,base,(0,1),price)
        brute=None
        for tape in product(*menus):
            n+=1
            x=absolute(q,raw,goals,tape,price)
            e=sum(isqrt(sq(q,raw,g,r))for g,r in zip(goals,tape,strict=True))
            y=x['score'],e,tuple(map(key,tape)),tape
            if brute is None or y<brute:brute=y
        assert new==brute
    q=19; raw=[(0,0,0),(19000,0,0)]
    a=((0,9),(1,10));b=((0,10),(1,9))
    x=absolute(q,raw,[(10000,0,0)]*2,[a,a],200)
    y=absolute(q,raw,[(10000,0,0)]*2,[a,b],200)
    assert x['score']==201 and y['score']==101
    def row(w):return ((0,w),(1,q-w))
    base=[row(8),row(9)]; price=300
    goals=[(11000,0,0),(10000,0,0)]
    menus=[[row(w)for w in (7,8,9)],[row(w)for w in (8,9,10)]]
    x0=absolute(q,raw,goals,base,price)
    y0=min(absolute(q,raw,goals,[r,base[1]],price)['score']
           for r in menus[0] if r!=base[0])
    y1=min(absolute(q,raw,goals,[base[0],r],price)['score']
           for r in menus[1] if r!=base[1])
    z=terminal_pair_dp(q,raw,goals,menus,base,(0,1),price)
    assert x0['score']==301 and (y0,y1)==(401,401) and z[0]==201
    assert colour_round(q,[95**2])==1 and colour_round(q,[94**2])==0
    return dict(exhaustive_cases=80,exhaustive_tapes=n,same_support_nearest=x,one_quantum=y,
                pair_exchange_baseline=x0['score'],best_single=[y0,y1],pair_score=z[0],pair_tape=z[3])

def main():
    print(json.dumps(dict(scope='all synthetic; no real inputs, generator, scorer, timing or standings',
        branch=full_toy_tests(),bound_cases=highk_mask_tests(),fee_changes_mask=mask_fee_reversal(),
        dropping_least_frequency=frequency_counterexample(),pair_dynamics=pair_tests()),indent=2))
if __name__=='__main__':main()
