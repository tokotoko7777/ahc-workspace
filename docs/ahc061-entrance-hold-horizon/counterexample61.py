#!/usr/bin/env python3
"""First artificial early-win/late-loss cut-policy witness; no development rows."""
import json
import random

from hold_horizon61 import (adjacent, make_state, official_order_graph, trial)

def toy_counterexample():
    # The smallest square where an outside own pawn can directly reach an
    # opponent's articulation (in 2x2 its only free cell is diagonal to it).
    n=3; A=adjacent(n); G=official_order_graph(n)
    g=4; rival=1; S=make_state(n,([1],[3,4,5]),[1,3])
    checked=0; tested_until=None; exemplar=None
    for U in (1,2,3):
        for s in range(96):
            checked+=1
            rg=random.Random(6109123+s)
            V=tuple(rg.randrange(3,26) for _ in range(n*n))
            weights=[tuple(rg.randrange(3,11)/10 for _ in range(4)) + (.3,)]
            tape=[((rg.random(),rg.random()),) for _ in range(7)]
            x=trial(A,G,V,U,S,1,7,7,g,g,rival,weights,tape,True)
            wins=[arm for arm in ('hold1','hold3') if x['comparisons'][4][arm]['points']>0
                  and x['comparisons'][7][arm]['points']<0]
            if wins:
                exemplar=dict(U=U,seed_suffix=s,arms_flipped=wins,V=V,weights=weights,tape=tape,
                    state=dict(owner=S.owner,level=S.level,pos=S.pos),result=x)
                break
        if exemplar:break
    return dict(checked_until_first=checked,example=exemplar)

if __name__=='__main__':
    d=toy_counterexample()
    assert d['checked_until_first']==11 and d['example']['arms_flipped']==['hold1']
    print(json.dumps(d,ensure_ascii=False,indent=2,sort_keys=True))
