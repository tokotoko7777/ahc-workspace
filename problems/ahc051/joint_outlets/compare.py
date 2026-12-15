#!/usr/bin/env python3
import csv
from collections import defaultdict
from pathlib import Path
from statistics import median
import sys

def read(file):
    d=defaultdict(dict)
    for r in csv.DictReader(Path(file).open()):
        key=(r["file"],r["seed"])
        assert r["arm"] not in d[key]
        d[key][r["arm"]]=r
    assert d
    allrows=list(d.values())
    assert all(set(x)==set(allrows[0]) for x in allrows)
    for row in allrows:
        assert len({v["input_sha"] for v in row.values()})==1
        base=row["incumbent"]
        for a,x in row.items():
            if x["warm"]:
                assert x["warm"]==base["score"] and x["signature"]==base["state_signature"],(a,row)
    return allrows

def pair(data,a,b):
    x=[int(r[a]["score"]) for r in data]
    y=[int(r[b]["score"]) for r in data]
    d=[v-u for u,v in zip(x,y,strict=True)]
    frac=[(v-u)/u for u,v in zip(x,y,strict=True)]
    m=max(range(len(frac)),key=frac.__getitem__)
    print(f"  {a} -> {b}: {sum(x):,} -> {sum(y):,} ({sum(y)/sum(x)-1:+.5%}), "
          f"{sum(z<0 for z in d)}W {sum(z==0 for z in d)}T {sum(z>0 for z in d)}L, "
          f"median Δ={median(d):+,.1f}, extremes={min(d):+,}/{max(d):+,}, "
          f"worst={frac[m]:+.5%} seed={data[m][a]['seed']}")

def run():
    total=0;mx=0.
    for file in sys.argv[1:]:
        data=read(file);arms=set(data[0]);total+=len(data)*len(arms)
        ns=[int(x["incumbent"]["N"]) for x in data]
        print(f"[{Path(file).stem}] {len(data)} cases / {len(data)*len(arms)} official+independent outputs: N={min(ns)}..{max(ns)}")
        for a in sorted(arms):
            rows=[x[a] for x in data]
            n=len(rows)
            col=lambda key: sum(int(x[key]) for x in rows)
            tm=[float(x["elapsed"]) for x in rows];mx=max(mx,max(tm))
            print(f"  {a}: mean={col('score')/n:,.2f} installed={col('installed')/n:.3f}, "
                  f"active={col('active')/n:.3f}, proc={col('reachable_proc')}/{sum(ns)}, "
                  f"wall sum={sum(tm):.6f}s median={median(tm):.6f}s max={max(tm):.6f}s")
            if rows[0]["warm"]:
                fields="trials sweeps sites legal blocked ancestor dots changed topology both earlier revived bypass same grafts restarts".split()
                print("   "+", ".join(f"{k}={col(k):,}" for k in fields)+f"; gain through accepted edits={sum(float(x['gain']) for x in rows):.6f}")
        for a,b in (("incumbent","fixed"),("incumbent","control"),("incumbent","joint"),("control","joint")):
            if {a,b}<=arms:pair(data,a,b)
    print(f"All verified solver outputs={total}, max wall={mx:.8f}s")
if __name__=="__main__":run()
