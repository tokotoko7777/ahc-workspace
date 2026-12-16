#!/usr/bin/env python3
"""Pure paired reduction; no historic input and no opponent source."""
from argparse import ArgumentParser
from collections import Counter,defaultdict
from pathlib import Path
import csv,json,math,re,statistics
p=ArgumentParser();p.add_argument('tables',nargs='+',type=Path)
p.add_argument('--ref',default='old');p.add_argument('--json',action='store_true')
a=p.parse_args()
def describe(A,B,ids):
    assert ids
    ds=[int(A[j]['score'])-int(B[j]['score']) for j in ids]
    b=[int(B[j]['score']) for j in ids]
    assert min(b)>0
    qs=[int(A[j]['queries'])-int(B[j]['queries']) for j in ids]
    rc=Counter();qs_total=0
    hard=0;deal=0;budget=0;dead=0;gen=0;sc_cpu=[]
    for j in ids:
        x=re.search(r'D2CUT ([0-9 ]+);',A[j]['diag'])
        if x:
            z=list(map(int,x[1].split()))
            for key,v in zip('pool potential rejected candidate asks accepted empty moves ns'.split(),z,strict=True):
                rc[key]+=v
            hard+=z[4]>0;deal+=z[5]>0
        x=re.search(r'D2CUTWORK ([0-9 ]+);',A[j]['diag'])
        if x:
            d,h,b0=map(int,x[1].split());dead+=d;gen+=h;budget+=b0
        if A[j].get('solver_cpu'):sc_cpu.append(float(A[j]['solver_cpu']))
    wins=sum(x<0 for x in ds)
    ties=ds.count(0)
    peak=max(zip(ds,b,ids),key=lambda x:x[0]/x[1])
    worst={'seed':peak[2],'cost':peak[1]+peak[0],'ref':peak[1],'delta':peak[0],'pct':100*peak[0]/peak[1]}
    return dict(n=len(ds),total=sum(b)+sum(ds),ref=sum(b),delta=sum(ds),
                change_pct=100*sum(ds)/sum(b),worst=worst,trim=sum(ds)-min(ds),
                win=wins,tie=ties,lose=len(ds)-wins-ties,
                max_wall=max(float(A[j]['wall']) for j in ids),mean_solver_cpu=(statistics.mean(sc_cpu) if sc_cpu else None),
                q_total=sum(int(A[j]['queries']) for j in ids),q_delta=sum(qs),q_equal=qs.count(0),
                action_saving=sum(int(A[j].get('late_gain',0)) for j in ids),
                cut_saving=sum(int(A[j].get('cut_gain',0)) for j in ids),
                small=sum(int(A[j]['exact_small'])+int(A[j].get('subset_small',0)) for j in ids),
                cut_cases_asked=hard,cut_cases_applied=deal,cut_budget=budget,cut_bound_reject=dead,cut_gen=gen,cut=dict(rc))
out={}
for file in a.tables:
    rows=defaultdict(dict)
    for r in csv.DictReader(file.open()):
        assert None not in r.values()
        assert r['seed'] not in rows[r['arm']]
        rows[r['arm']][r['seed']]=r
    assert a.ref in rows
    ids=sorted(set.intersection(*(set(d) for d in rows.values())))
    if not ids:continue
    out[file.stem]={}
    for arm,row in rows.items():
        assert all(row[s]['input_sha']==rows[a.ref][s]['input_sha'] for s in ids)
        out[file.stem][arm]=r=describe(row,rows[a.ref],ids)
        if not a.json:
            c=r['cut']
            summary=f"{file.stem:<12} {arm:<20} {r['n']:>2} {r['total']:>9} {r['delta']:>7} {r['change_pct']:>7.3f}% {r['win']}W{r['tie']}T{r['lose']}L trim={r['trim']} worst={r['worst']['pct']:.3f}% wall={r['max_wall']:.5f} Q={r['q_total']} ΔQ={r['q_delta']}"
            if c:summary+=f" cut {c['asks']}/{c['accepted']}/{c['empty']} gain={r['cut_saving']} no-ask={len(ids)-r['cut_cases_asked']} time={c['ns']/1e6:.3f}ms"
            print(summary)
if a.json:print(json.dumps(out,ensure_ascii=False,indent=2))
