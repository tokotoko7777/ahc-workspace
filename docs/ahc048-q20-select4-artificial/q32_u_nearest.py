#!/usr/bin/env python3
"""Artificial exact nearest for Q32, <=3 support, and no-wrap readiness caps."""
import argparse
from collections import Counter
from itertools import combinations
import json
import random


def dot(a,b):
    return sum(x*y for x,y in zip(a,b))


def diff(a,b):
    return tuple(x-y for x,y in zip(a,b))


def scale(a,m):
    return tuple(x*m for x in a)


def plus(a,b):
    return tuple(x+y for x,y in zip(a,b))


def clamp(x,lo,hi):
    return max(lo,min(x,hi))


def on_line(w,u,lo,hi):
    """Return exact tied nearest neighbors or both endpoints for a flat line."""
    if lo>hi: return ()
    g=dot(u,u)
    if not g: return (lo,hi) if lo<hi else (lo,)
    d=-dot(w,u)//g
    a,b=clamp(d,lo,hi),clamp(d+1,lo,hi)
    return (a,b) if a<b else (a,)


def bound_interval(a,b,c,lo,hi,cut,counter):
    """Integer interval with a*n*n+2*b*n+c<=cut. Equality must remain."""
    if lo>hi: return None
    def ok(n):
        counter["bound_values"]+=1
        return (a*n+2*b)*n+c<=cut
    if a==0:
        assert b==0
        return (lo,hi) if ok(lo) else None
    assert a>0
    d=(-b)//a
    s,t=clamp(d,lo,hi),clamp(d+1,lo,hi)
    m=min((s,t),key=lambda n:((a*n+2*b)*n+c,n))
    if not ok(m): return None
    if ok(lo): left=lo
    else:
        x,y=lo,m
        while y-x>1:
            j=(x+y)//2
            if ok(j): y=j
            else: x=j
        left=y
    if ok(hi): right=hi
    else:
        x,y=m,hi
        while y-x>1:
            j=(x+y)//2
            if ok(j): x=j
            else: y=j
        right=x
    return left,right


def nearest_fast(p,y,ready,Q):
    """Only palette geometry precompute is assumed; no O(Q^2*K^3) catalogue."""
    K=len(p)
    budget=tuple(ready)
    assert K==len(budget) and 1<=K<=20 and all(0<=v<=Q for v in budget)
    best=None
    counts=Counter()

    def consider(ids,weights,z):
        nonlocal best
        counts["actual_candidates"]+=1
        # ids sorted is independent of the choice of outer line coordinate.
        canon=tuple(sorted(zip(ids,weights)))
        val=(dot(z,z),tuple(k for k,_ in canon),tuple(v for _,v in canon))
        if best is None or val<best: best=val

    neg_y=scale(y,-Q)
    # Direct pure addition/serving does not draw from a retained lot.
    for i in range(K): consider((i,),(Q,),plus(scale(p[i],Q),neg_y))

    for i,j in combinations(range(K),2):
        u=diff(p[i],p[j])
        w=scale(diff(p[j],y),Q)
        lo,hi=max(1,Q-budget[j]),min(budget[i],Q-1)
        for n in on_line(w,u,lo,hi):
            consider((i,j),(n,Q-n),plus(w,scale(u,n)))

    for ijk in combinations(range(K),3):
        counts["triangles"]+=1
        i=min(ijk,key=lambda k:(budget[k],k))
        j,k=(a for a in ijk if a!=i)
        # n_i>=1, and there must exist positive n_j,n_k within their capacities.
        lo,hi=max(1,Q-budget[j]-budget[k]),min(budget[i],Q-2)
        if lo>hi or not budget[j] or not budget[k]:
            counts["cap_reject"]+=1
            continue
        v,u=diff(p[i],p[k]),diff(p[j],p[k])
        w=scale(diff(p[k],y),Q)
        vv,vu,uu=dot(v,v),dot(v,u),dot(u,u)
        wv,wu,ww=dot(w,v),dot(w,u),dot(w,w)
        if uu:
            a=vv*uu-vu*vu
            b=wv*uu-wu*vu
            c=ww*uu-wu*wu
            den=uu
        else:
            a,b,c,den=vv,wv,ww,1
        interval=bound_interval(a,b,c,lo,hi,best[0]*den,counts)
        if interval is None:
            counts["bound_reject"]+=1
            continue
        for n in range(interval[0],interval[1]+1):
            if (a*n+2*b)*n+c>best[0]*den:
                counts["tail_reject"]+=1
                continue
            s0,s1=max(1,Q-n-budget[k]),min(budget[j],Q-n-1)
            if s0>s1: continue
            counts["integer_lines"]+=1
            v1=plus(w,scale(v,n))
            for m in on_line(v1,u,s0,s1):
                consider((i,j,k),(n,m,Q-n-m),plus(v1,scale(u,m)))
    return best,counts


def exhaustive(p,y,ready,Q):
    """No pruning, no lines, no geometric projection; count all weight triples."""
    best=None
    candidates=0
    for size in (1,2,3):
        for ids in combinations(range(len(p)),size):
            if size==1:
                recipes=((Q,),)
            elif size==2:
                recipes=((a,Q-a) for a in range(1,Q)
                         if a<=ready[ids[0]] and Q-a<=ready[ids[1]])
            else:
                recipes=((a,b,Q-a-b) for a in range(1,Q-1) for b in range(1,Q-a)
                         if a<=ready[ids[0]] and b<=ready[ids[1]] and Q-a-b<=ready[ids[2]])
            for weights in recipes:
                z=tuple(sum(p[k][axis]*t for k,t in zip(ids,weights))-Q*y[axis] for axis in range(3))
                candidate=(sum(dx*dx for dx in z),ids,weights)
                if best is None or candidate<best: best=candidate
                candidates+=1
    return best,candidates


def synthetic_cases():
    rng=random.Random(0x04816_32)
    base=((0,0,0),(32000,0,0))
    cases=[
        ("odd_grid_exact",base,(1000,0,0),(32,32),32),
        ("even_grid_misses",base,(1000,0,0),(16,16),16),
        ("caps_block_odd",base,(17000,0,0),(16,16),32),
        ("caps_allow_odd",base,(17000,0,0),(15,17),32),
        ("direct_last_resort",base,(16000,0,0),(1,1),32),
        ("duplicated",((0,0,0),(0,0,0),(32000,0,0),(32000,0,0)),
             (15000,0,0),(10,12,12,11),32),
        ("collinear_ties",((0,0,0),(0,0,0),(32000,32000,32000),(64000,64000,64000),
             (0,0,0)),(51111,51011,51211),(7,5,13,21,9),32),
        ("noncollinear_small_gram",((0,0,0),(99999,100000,0),(99998,99999,0),(0,0,1)),
             (57200,57201,0),(32,32,32,32),32),
    ]
    for i in range(64):
        Q=(4,8,16,32)[i//16]
        K=3+rng.randrange(4)
        style=i%4
        if style==0: p=tuple(tuple(rng.randrange(0,100001) for _ in range(3)) for c in range(K))
        elif style==1: p=((0,0,0),(30000,0,0),(30000,0,0))+tuple((10000*c,0,0) for c in range(K-3))
        elif style==2: p=((0,0,50000),(100000,100000,50000))+tuple(
            (rng.randrange(100001),rng.randrange(100001),50000) for c in range(K-2))
        else: p=tuple((61000+i,61000+i+rng.randrange(8),61000+i+rng.randrange(16)) for _ in range(K))
        if style==0: y=tuple(rng.randrange(100001) for _ in range(3))
        elif style==1: y=(rng.randrange(45000),0,0)
        elif style==2: y=(rng.randrange(100001),rng.randrange(100001),50000+i%2)
        else: y=p[1]
        cap=tuple(Q if c%3==0 or i%7==0 else rng.randrange(0,Q+1) for c in range(K))
        cases.append((f"synthetic_{i:02}",p,y,cap,Q))
    q=32
    K=20
    p=tuple(tuple(rng.randrange(100001) for _ in range(3)) for _ in range(K))
    y=(32000,51000,61000)
    # All 20 pure directions are evaluated. Some zero/small mixed capacities
    # keep this independent exhaustive QA small; the all-open bound is analytic.
    cases.append(("twenty_caps",p,y,tuple(32 if i%3==0 else i%5 for i in range(K)),q))
    return cases


def arithmetic_edge_checks():
    counts=Counter()
    rng=random.Random(0x32048)
    for i in range(1500):
        a=rng.randrange(9)
        b=rng.randrange(-40,41) if a else 0
        c=rng.randrange(-200,301)
        lo=rng.randrange(-35,36)
        hi=lo+rng.randrange(33)
        cut=rng.randrange(-201,2001)
        want=[n for n in range(lo,hi+1) if (a*n+2*b)*n+c<=cut]
        expected=(min(want),max(want)) if want else None
        assert expected==bound_interval(a,b,c,lo,hi,cut,counts)
    return {"convex_interval_cases":1500,"convex_interval_integer_evaluations":counts["bound_values"]}


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.parse_args()
    counts=Counter()
    special={}
    for name,p,y,c,Q in synthetic_cases():
        best,work=nearest_fast(p,y,c,Q)
        ref,total=exhaustive(p,y,c,Q)
        assert best==ref,(name,best,ref,c,Q)
        counts.update(work)
        counts["exhaustive_candidates"]+=total
        counts["cases"]+=1
        if not name.startswith("synthetic_"):
            d,ids,weights=best
            special[name]={"Q":Q,"integer_numerator_dist2":d,"ids":ids,"weights":weights}
    assert special["odd_grid_exact"]["integer_numerator_dist2"]==0
    assert special["even_grid_misses"]["integer_numerator_dist2"]>0
    assert special["caps_block_odd"]["weights"]==(16,16)
    assert special["caps_allow_odd"]["weights"]==(15,17)
    assert len(special["direct_last_resort"]["ids"])==1
    print(json.dumps({"artificial_only":True,"counts":dict(counts),
          "arithmetic":arithmetic_edge_checks(),"special":special,
          "clock_or_score_comparison":False},sort_keys=True,indent=2))


if __name__=="__main__":
    main()
