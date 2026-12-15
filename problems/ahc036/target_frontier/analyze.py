#!/usr/bin/env python3
"""Independently count A-window components and stratify actual score differences."""
import argparse
import csv
import json
from pathlib import Path
from statistics import mean

def records(p):
    with p.open() as f:return list(csv.DictReader(f))

def components(case,output):
    d=list(map(int,case.split()))
    n,m,t,la,lb=d[:5]
    links=[set() for _ in range(n)]
    for i in range(5,5+2*m,2):
        x,y=d[i:i+2];links[x].add(y);links[y].add(x)
    a=list(map(int,output.splitlines()[0].split()))
    assert len(a)==la
    raw=0
    seen=set()
    for i in range(la-lb+1):
        idle=set(a[i:i+lb])
        while idle:
            group=todo=[min(idle)]
            idle.remove(todo[0])
            for u in todo:
                more=idle.intersection(links[u])
                idle.difference_update(more)
                todo.extend(sorted(more))
            seen.add(tuple(sorted(group)))
            raw+=1
    return raw,len(seen)

def summarize(work,part):
    cs={r["seed"]:r for r in records(work/"cases.csv") if r["cohort"]==part}
    by={}
    for r in records(work/(part+".csv")):
        by.setdefault(r["seed"],{})[r["arm"]]=r
    summary={"component_cases":[]}
    for seed,c in cs.items():
        raw,unique=components((work/"in"/c["file"]).read_bytes(),
                              (work/(c["file"]+".fixed.out")).read_bytes())
        assert int(by[seed]["fixed"]["components"])==unique
        summary["component_cases"].append(dict(seed=seed,lb=int(c["lb"]),raw=raw,unique=unique))
    summary["raw_components"]=sum(r["raw"] for r in summary["component_cases"])
    summary["distinct_components"]=sum(r["unique"] for r in summary["component_cases"])
    summary["target_frontier_multi"]=sum(int(g["fixed"]["multi"]) for g in by.values())
    summary["target_frontier_mean_size"]=mean(int(g["fixed"]["witnesses"])/600 for g in by.values())
    summary["by_lb"]={}
    for l,h in [(4,9),(10,16),(17,24)]:
        groups=[by[s] for s,c in cs.items() if l<=int(c["lb"])<=h]
        if not groups:continue
        pair=lambda x,y:[int(q[y]["score"])-int(q[x]["score"]) for q in groups]
        full=pair("greedy","fixed")
        time=pair("control","joint")
        summary["by_lb"][f"{l}-{h}"]=dict(n=len(groups),fixed_delta=sum(full),joint_delta=sum(time),
            joint_wtl=[sum(z<0 for z in time),time.count(0),sum(z>0 for z in time)])
    return summary

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("work",type=Path)
    a=p.parse_args()
    print(json.dumps({s:summarize(a.work,s) for s in ("dev","holdout")},indent=2))
