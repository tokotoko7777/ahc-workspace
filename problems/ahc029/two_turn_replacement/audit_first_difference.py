#!/usr/bin/env python3
"""Offline diagnosis only: use the hidden tester inputs AFTER policies were frozen.

At the first differing action the two solvers have identical public history.
For each of those two actions we can replay the next current-case replacements
and offers. Never import this script or its data in the online solver.
"""
import argparse
import csv
import json
from collections import defaultdict
from pathlib import Path
from benchmark import Game,csv_save

def items(a):
    return [tuple(map(int,z.split())) for z in a.splitlines() if z and not z.startswith(b"#")]


def best_next(projects,hand):
    mx=0
    for kind,w in hand:
        if kind==0:
            mx=max(mx,max([v for h,v in projects if h<=w],default=0))
        elif kind==1:
            mx=max(mx,sum(v for h,v in projects if h<=w))
    return mx


def oracle(g,action):
    c,j=action
    kind,w=g.hand[c]
    assert kind<4 and g.turn<g.t-1
    p=g.p[:]
    slot=[]
    paid=0
    for i,(h,v) in enumerate(p):
        if i!=j and kind in (0,2):continue
        if kind>=2:slot.append(i)
        elif h>w:p[i]=(h-w,v)
        else:
            paid+=v
            slot.append(i)
    for off,i in enumerate(slot):
        h,v=g.queue[g.pos+off]
        p[i]=(h<<g.l,v<<g.l)
    free=with_actual_menu=None
    for n,(kind,w,p0) in enumerate(g.offers[g.turn]):
        cost=p0<<g.l
        if cost>g.money+paid:continue
        hand=g.hand[:]
        hand[c]=(kind,w<<g.l)
        current=paid+best_next(p,hand)-cost
        if n==0:free=current
        with_actual_menu=current if with_actual_menu is None else max(with_actual_menu,current)
    assert free is not None and with_actual_menu is not None
    return free,with_actual_menu,paid


def played(g,trace,t):
    c,j=trace[2*t]; a,=trace[2*t+1]
    g.play(c,j)
    offer=g.menu[a]
    cash=g.money
    g.pick(c,a)
    return cash,offer


def trajectory(data,z,cut):
    g=Game(data)
    near=post_cash=0
    bought=[]
    for t in range(g.t):
        cash,offer=played(g,z,t)
        if cut<=t<cut+2:
            near=g.money
        if offer[0]==4:
            bought.append((t+1,offer[2],cash,g.money))
        if t==cut-1:
            post_cash=g.money
    return near-post_cash,bought


def main():
    p=argparse.ArgumentParser()
    p.add_argument('work',type=Path)
    a=p.parse_args();work=a.work
    rows=list(csv.DictReader((work/'cases.csv').open()))
    final={}
    for g in ('dev','holdout'):
        for v in csv.DictReader((work/(g+'.csv')).open()):
            final[v['seed'],v['arm']]=v
    report=[]
    for r in rows:
        if r['split']=='bare':continue
        d=(work/'in'/r['file']).read_bytes()
        base=items((work/(r['file']+'.base.txt')).read_bytes())
        for arm in ('veto','both'):
            alt=items((work/(r['file']+'.'+arm+'.txt')).read_bytes())
            s0,s1=(int(final[r['seed'],u]['score']) for u in ('base',arm))
            if base==alt:
                assert s0==s1
                continue
            first=next(i for i,(x,y) in enumerate(zip(base,alt,strict=True)) if x!=y)
            assert first%2==0
            cut=first//2
            g=Game(d)
            for t in range(cut):played(g,base,t)
            kind0,kind1=g.hand[base[first][0]][0],g.hand[alt[first][0]][0]
            assert (kind0<2)!=(kind1<2) and max(kind0,kind1) in (2,3)
            free0,with0,pay0=oracle(g,base[first])
            free1,with1,pay1=oracle(g,alt[first])
            realized0,bought0=trajectory(d,base,cut)
            realized1,bought1=trajectory(d,alt,cut)
            report.append(dict(split=r['split'],seed=r['seed'],arm=arm,first_change=cut+1,
                               level=g.l,money_before=g.money,action="add_cancel" if kind0<2 else "veto_cancel",
                               base_kind=kind0,new_kind=kind1,
                               free_base=free0,free_new=free1,free_delta=free1-free0,
                               revealed_offer_base=with0,revealed_offer_new=with1,revealed_offer_delta=with1-with0,
                               two_turn_actual_base=realized0,two_turn_actual_new=realized1,
                               two_turn_actual_delta=realized1-realized0,
                               base_score=s0,new_score=s1,final_delta=s1-s0,
                               base_last_growth_purchases=json.dumps(bought0[-3:],separators=(',',':')),
                               new_last_growth_purchases=json.dumps(bought1[-3:],separators=(',',':'))))
    csv_save(work/'first-difference.csv',report)
    summary=defaultdict(list)
    for z in report:
        summary['/'.join(z[t] for t in ('split','arm','action'))].append(z)
    old={}
    for k,v in summary.items():
        old[k]={'n':len(v)}
        for label in ('free_delta','revealed_offer_delta','two_turn_actual_delta','final_delta'):
            t=[x[label] for x in v]
            old[k][label]={'wtl':[sum(x>0 for x in t),sum(x==0 for x in t),sum(x<0 for x in t)],'sum':sum(t)}
    (work/'first-difference-summary.json').write_text(json.dumps(old,indent=2)+"\n")
    print(json.dumps(old,indent=2))

if __name__=="__main__":
    main()
