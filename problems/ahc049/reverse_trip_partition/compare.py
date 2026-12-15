#!/usr/bin/env python3
"""Report source of gains separately from total output differences."""
from collections import defaultdict
from statistics import median
from pathlib import Path
import csv
import sys

def read(f):
    a=defaultdict(dict)
    for r in csv.DictReader(Path(f).open()):
        k=r["file"],r["seed"]
        assert r["arm"] not in a[k]
        a[k][r["arm"]]=r
    all_=list(a.values())
    assert all_ and all(set(x)==set(all_[0]) for x in all_)
    return all_

def sumcol(a,k):
    return sum(int(x[k] or 0) for x in a)

def pair(data,a,b):
    first=[r[a] for r in data]
    second=[r[b] for r in data]
    x,y=sumcol(first,"moves"),sumcol(second,"moves")
    d=[int(v["moves"])-int(u["moves"]) for u,v in zip(first,second,strict=True)]
    s=[int(v["moves"])/int(u["moves"])-1 for u,v in zip(first,second,strict=True)]
    w,t,l=sum(i<0 for i in d),sum(i==0 for i in d),sum(i>0 for i in d)
    i=s.index(max(s))
    print(f"  {a} -> {b}: {x:,} -> {y:,} ({y/x-1:+.5%}), {w}W {t}T {l}L, "
          f"medianΔ={median(d):g}, extremes={min(d):+}/{max(d):+}, maxRelΔ={s[i]:+.5%} seed={first[i]['seed']}")

def main():
    total=0;max_wall=0.
    for file in sys.argv[1:]:
        d=read(file)
        arms=set(d[0])
        total+=len(d)*len(arms)
        print(f"[{Path(file).stem}] {len(d)} cases / {len(d)*len(arms)} official+independent outputs")
        for a in sorted(arms):
            x=[r[a] for r in d]
            tm=[float(z["wall_s"]) for z in x]
            max_wall=max(max_wall,max(tm))
            print(f"  {a}: moves={sumcol(x,'moves'):,} score={sumcol(x,'score'):,} trips={sumcol(x,'trips'):,}"
                f" minMargin={min(int(z['min_margin']) for z in x)} maxCommands={max(int(z['commands']) for z in x):,}"
                f" maxWall={max(tm):.7f}s medianWall={median(tm):.7f}s probes={sumcol(x,'probes'):,}"
                f" widened={sumcol(x,'extra_completed'):,} rescans={sumcol(x,'calls'):,}"
                f" complete={sumcol(x,'dp_completed'):,} cuts={sumcol(x,'cuts'):,}"
                f" reorder={sumcol(x,'singles')} pairChanges={sumcol(x,'pairs'):,}"
                f" withinSaved={sumcol(x,'savings'):,} labels={sumcol(x,'labels'):,}"
                f" transitions={sumcol(x,'transitions'):,} dominated={sumcol(x,'pruned'):,}"
                f" partition_ops={sumcol(x,'partition_work'):,}")
        if {"saved","warm"}<=arms:
            assert all(z["saved"]["out_sha"]==z["warm"]["out_sha"] for z in d)
        if {"move_swap","hybrid"}<=arms and d[0]["hybrid"]["before_polish"]:
            print("  equal before-polish move counts: ",sum(z["move_swap"]["before_polish"]==z["hybrid"]["before_polish"] for z in d),"/",len(d))
        for a,b in (("warm","reorder"),("warm","pairs"),("warm","wide"),("wide","hybrid"),("saved","hybrid"),("move_swap","hybrid")):
            if {a,b}<=arms:pair(d,a,b)
    print(f"All verified solver outputs={total}, max wall={max_wall:.7f}s")

if __name__=="__main__":
    main()
