#!/usr/bin/env python3
"""Artificial no-wrap two-delivery counterexample, verified on the same U board."""
from collections import Counter
from fractions import Fraction
from itertools import combinations
from functools import lru_cache
import argparse
import json
import math
import hashlib

from q32_u_physical import build, Replay, Q
from q32_u_nearest import nearest_fast, exhaustive


def legal(ready):
    K=len(ready)
    for i in range(K): yield (i,),(Q,)
    for i,j in combinations(range(K),2):
        for a in range(1,Q):
            if a<=ready[i] and Q-a<=ready[j]: yield (i,j),(a,Q-a)
    for i,j,k in combinations(range(K),3):
        for a in range(1,Q):
            for b in range(1,Q-a):
                if a<=ready[i] and b<=ready[j] and Q-a-b<=ready[k]:
                    yield (i,j,k),(a,b,Q-a-b)


def ready(stock):
    return tuple(v or Q for v in stock)


def step(stock,ids,ws):
    arr=list(stock)
    if len(ids)>1:
        for i,w in zip(ids,ws):
            v=(stock[i] or Q)-w
            assert v>=0
            arr[i]=v
    return tuple(arr)


def dist_num(p,y,recipe):
    ids,ws=recipe
    assert all(t[1:]==(0,0) for t in p) and y[1:]==(0,0)
    return abs(sum(p[i][0]*w for i,w in zip(ids,ws))-Q*y[0])


def audit_render(K,prefix,d,choice):
    x,y=choice
    rows=prefix+[dict(zip(*x)),dict(zip(*y))]
    plan=build(K,rows)
    bounds=plan.bounds()
    raw=plan.wire()
    replay=Replay(raw,rows,K).run()
    assert replay.snapshots==plan.trace
    return {"prefix_ready":list(replay.snapshots[len(prefix)-1]["stock"]) if prefix else [0]*K,
            "after_first":replay.snapshots[len(prefix)]["stock"],
            "after_second":replay.snapshots[len(prefix)+1]["stock"],
            "pours":bounds["V"],"ops":bounds["ops"],
            "axis_distances_numerators_Q":d,
            "axis_distance_sum_in_1e5_color_units":str(Fraction(sum(d),Q)),
            "recipes":[dict(zip(*x)),dict(zip(*y))],
            "operation_sha256":hashlib.sha256(raw).hexdigest()}


def case(name,p,prefix,goals):
    K=len(p)
    pre=build(K,prefix)
    stock=tuple(s.stock() for s in pre.state)
    chosen=()
    greedy=[]
    for g in goals:
        best,_=nearest_fast(p,g,ready(stock),Q)
        ref,_=exhaustive(p,g,ready(stock),Q)
        assert best==ref
        _,ids,ws=best
        chosen+=((ids,ws),)
        greedy.append(dist_num(p,g,(ids,ws)))
        stock=step(stock,ids,ws)
    start=tuple(s.stock() for s in pre.state)
    trials=Counter()

    @lru_cache(None)
    def all_second(state):
        best,total=exhaustive(p,goals[1],ready(state),Q)
        trial=math.isqrt(best[0])
        assert trial*trial==best[0]
        trials["distinct_second_states"]+=1
        trials["second_legal_recipes"]+=total
        return trial,best[1:]

    def all_two():
        nonlocal trials
        out=None
        for a in legal(ready(start)):
            trials["first_legal_recipes"]+=1
            err0=dist_num(p,goals[0],a)
            err1,b=all_second(step(start,*a))
            z=(err0+err1,a,b,err0,err1)
            if out is None or z<out: out=z
        return out

    best=all_two()
    assert best[0]<=sum(greedy)
    g=audit_render(K,prefix,greedy,chosen)
    exact=audit_render(K,prefix,[best[3],best[4]],(best[1],best[2]))
    return {"name":name,"axis_coordinates":[x[0] for x in p],
            "targets":[x[0] for x in goals],"prelude":prefix,
            "greedy_exact_one":g,"oracle_two":exact,"exhaustive_counts":dict(trials)}


def main():
    argparse.ArgumentParser(description=__doc__).parse_args()
    negative=case("empty_before_next_target",
                  ((32000,0,0),(0,0,0),(100000,0,0)),[{0:12,2:20}],
                  ((19000,0,0),(20000,0,0)))
    neutral=case("complement_no_gain_needed",
                 ((32000,0,0),(0,0,0)),[],((15000,0,0),(17000,0,0)))
    g,o=negative["greedy_exact_one"],negative["oracle_two"]
    assert g["prefix_ready"]==o["prefix_ready"]==[20,0,12]
    assert g["after_first"]==[1,19,12] and o["after_first"]==[0,20,12]
    assert g["axis_distance_sum_in_1e5_color_units"]=="12000"
    assert o["axis_distance_sum_in_1e5_color_units"]=="1000"
    assert g["pours"]==o["pours"]==4
    assert neutral["greedy_exact_one"]["axis_distance_sum_in_1e5_color_units"]=="0"
    assert neutral["oracle_two"]["axis_distance_sum_in_1e5_color_units"]=="0"
    print(json.dumps({"artificial_only":True,
                      "cases":[negative,neutral],"official_score_or_time":False},sort_keys=True,indent=2))


if __name__=="__main__":
    main()
