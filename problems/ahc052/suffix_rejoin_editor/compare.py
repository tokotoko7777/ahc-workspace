#!/usr/bin/env python3
from collections import defaultdict
import csv
from pathlib import Path
from statistics import median
import sys

def load(f):
    groups=defaultdict(dict)
    for r in csv.DictReader(Path(f).open()):
        x=groups[(r["file"],r["seed"])]
        assert r["arm"] not in x
        x[r["arm"]]=r
    g=list(groups.values());assert g
    assert all(set(g[0])==set(x) for x in g)
    for x in g:
        assert len({r["input_sha"] for r in x.values()})==1
        if "incumbent" in x:
            y=x["incumbent"]
            for a,r in x.items():
                if r["warm"]:assert (r["warm"],r["signature"])==(y["turns"],y["state_signature"])
    return g

def pair(rows,a,b):
    x=[int(d[a]["turns"]) for d in rows];y=[int(d[b]["turns"]) for d in rows]
    d=[v-u for u,v in zip(x,y,strict=True)]
    rel=[v/u-1 for u,v in zip(x,y,strict=True)]
    m=max(range(len(rel)),key=rel.__getitem__)
    print(f"  {a} -> {b}: {sum(x):,} -> {sum(y):,} turns ({sum(y)/sum(x)-1:+.5%}), "
          f"{sum(z<0 for z in d)}W {sum(z==0 for z in d)}T {sum(z>0 for z in d)}L, "
          f"median {median(d):+g}, best/worst {min(d):+}/{max(d):+}, worst {rel[m]:+.5%} "
          f"seed={rows[m][a]['seed']}")

def run():
    total=0;max_wall=0.
    for f in sys.argv[1:]:
        rows=load(f);arms=sorted(rows[0]);n=len(rows);total+=len(rows)*len(arms)
        print(f"[{Path(f).stem}] {n} cases / {n*len(arms)} verified official+independent outputs")
        for a in arms:
            q=[x[a] for x in rows]
            col=lambda k:sum(int(z[k] or 0) for z in q)
            tm=[float(z["wall_s"]) for z in q];max_wall=max(max_wall,max(tm))
            vals="restarts candidates shortsteps fullsuffix dirty accepted deletes repaired repairs_offered complete_improved".split()
            print(f"  {a}: turns={col('turns'):,} score={col('score'):,} "
                  f"median wall={median(tm):.7f}s max wall={max(tm):.7f}s wall sum={sum(tm):.7f}s")
            if q[0]["warm"]:print("   "+", ".join(f"{k}={col(k):,}" for k in vals))
        for a,b in (("legacy","incumbent"),("incumbent","greedy"),("incumbent","restart"),("incumbent","editor"),("restart","editor"),("greedy","editor")):
            if a in arms and b in arms:pair(rows,a,b)
    print(f"All verified solver outputs={total}, max wall={max_wall:.8f}s")
if __name__=="__main__":run()
