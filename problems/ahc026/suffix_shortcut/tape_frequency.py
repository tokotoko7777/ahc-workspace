#!/usr/bin/env python3
"""Describe rehandling occurrences in saved archive tapes; do not rerun the solver."""
import argparse
from collections import Counter
import csv
from pathlib import Path
import bench


def tally(src,answer):
    bench.replay(src,answer)
    n,m,*ids=map(int,src.split())
    h=n//m
    piles=[ids[i*h:(i+1)*h] for i in range(m)]
    places={box:s for s,p in enumerate(piles) for box in p}
    last=[-1]*(n+1)
    touched=[-1]*m
    history={}
    now=1
    z=Counter()
    for j,line in enumerate(answer.splitlines()):
        box,dst=map(int,line.split())
        a=places[box]
        if not dst:
            assert piles[a].pop()==now
            now+=1
            touched[a]=j
            continue
        b=dst-1
        idx=piles[a].index(box)
        cargo=tuple(piles[a][idx:])
        i=last[box]
        if i>=0:
            fa,fb,first,oldcur=history[i]
            if fb==a and first[-len(cargo):]==cargo and all(last[v]==i for v in cargo):
                z["all_rehandles"]+=1
                if fa!=b:
                    z["distinct_destination"]+=1
                    z["late_distinct"]+=oldcur>=85
                    z["quiet_distinct"]+=touched[b]<i
                    z["quiet_late_distinct"]+=(oldcur>=85 and touched[b]<i)
                    z["late_touched_distinct"]+=(oldcur>=85 and touched[b]>=i)
                elif first==cargo and touched[b]==i:
                    z["near_bounce"]+=1
        history[j]=(a,b,cargo,now)
        for v in cargo:
            last[v]=j
            places[v]=b
        touched[a]=touched[b]=j
        piles[b].extend(cargo)
        del piles[a][idx:]
    return {f:z[f] for f in ("all_rehandles","distinct_destination","late_distinct",
                              "quiet_distinct","quiet_late_distinct","late_touched_distinct","near_bounce")}


if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("run",type=Path)
    p.add_argument("output",type=Path)
    a=p.parse_args()
    with (a.run/"cases.csv").open() as f:
        r=[z for z in csv.DictReader(f) if z["cohort"]!="bare"]
    rows=[]
    for z in r:
        src=(a.run/"in"/z["file"]).read_bytes()
        ans=(a.run/(z["file"]+".archive.out")).read_bytes()
        assert bench.sha(src)==z["input_sha256"]
        rows.append(dict(cohort=z["cohort"],seed=z["seed"],**tally(src,ans)))
    bench.save(a.output,rows)
    for g in ("dev","holdout"):
        ts=[z for z in rows if z["cohort"]==g]
        print(g, {k:sum(z[k] for z in ts) for k in ts[0] if k not in ("cohort","seed")})
