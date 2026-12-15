#!/usr/bin/env python3
import csv
from collections import defaultdict
from pathlib import Path
from statistics import median
import sys

def load(f):
    paths=defaultdict(dict)
    for a in csv.DictReader(Path(f).open()):
        assert a["arm"] not in paths[a["file"],a["seed"]]
        paths[a["file"],a["seed"]][a["arm"]]=a
    return list(paths.values())

def count(a,x):
    return sum(int(d[x] or 0) for d in a)

def compare(a,b,items):
    x,y=[r[a] for r in items],[r[b] for r in items]
    u,v=count(x,"score"),count(y,"score")
    d=[int(e["score"])-int(f["score"]) for f,e in zip(x,y,strict=True)]
    ratios=[int(e["score"])/int(f["score"])-1 for f,e in zip(x,y,strict=True)]
    w,t,l=sum(n>0 for n in d),sum(n==0 for n in d),sum(n<0 for n in d)
    worst=min(range(len(x)),key=lambda i:ratios[i])
    print(f"  {a} -> {b}: {u:,} -> {v:,} ({v/u-1:+.6%}), {w}W{t}T{l}L, "
          f"median Δ={median(d):g}, min/max Δ={min(d):+}/{max(d):+}, "
          f"worstRatio={min(ratios):+.5%} (seed {x[worst]['seed']})")

def verify_pools(paths):
    for f in paths:
        x=list(csv.DictReader(Path(f).open()))
        if not x:continue
        cases=set(z["seed"] for z in x)
        assert len(x)==7*len(cases)
        diff=[float(z["shared_best"])-float(z["shared_start0"]) for z in x]
        print(f"[{Path(f).stem}] {len(x)} fixed models, {12*len(x)} starts, "
            f"raw gain>{1e-10:g}: {sum(v>1e-10 for v in diff)}, rounded gains {sum(int(z['rounded_delta'])>0 for z in x)}, "
            f"max delta {max(diff):.12g}, max independent error {max(float(z['max_independent_error']) for z in x):.12g}, "
            f"start-0 reaches all states {sum(int(z['reachable_from0'])==12 for z in x)}, "
            f"strongly connected {sum(int(z['scc'])==1 for z in x)}, "
            f"multiple closed classes {sum(int(z['closed'])>1 for z in x)}")

def main():
    paths=[x for x in sys.argv[1:] if "pool" not in Path(x).name]
    alln=0
    ma=0.
    for f in paths:
        x=load(f)
        arms=set(x[0])
        assert all(set(z)==arms for z in x)
        n=len(x)*len(arms)
        alln+=n
        print(f"[{Path(f).stem}] {len(x)} cases, {n} official+independent outputs")
        for y in sorted(arms):
            r=[a[y] for a in x]
            wall=[float(a["wall_s"]) for a in r]
            ma=max(ma,max(wall))
            print(f" {y}: score={count(r,'score'):,}, warm_steps={count(r,'warm_steps'):,}, extra_steps={count(r,'extra_steps'):,}, "
                f"peaks={count(r,'peaks')}, extra_completed={count(r,'extra_full')}, shortlist={count(r,'intermediate')}, "
                f"shortlist_new_incumbents={count(r,'inter_new_best')}, fixed_shortlist={count(r,'fixed_intermediate')}, "
                f"medianWall={median(wall):.7f}s, maxWall={max(wall):.7f}s")
        for a,b in (("fixed","starts"),("fixed","fixed_shortlist"),("fast_fixed","starts"),
                    ("fast_fixed","control"),("scalar_control","control"),
                    ("saved","control"),("saved","shortlist")):
            if {a,b}<=arms:
                compare(a,b,x)
        if {"control","shortlist"}<=arms:compare("control","shortlist",x)
    print(f"All verified outputs={alln}, maxWall={ma:.7f}s")
    verify_pools([x for x in sys.argv[1:] if "pool" in Path(x).name])

if __name__=="__main__":
    main()
