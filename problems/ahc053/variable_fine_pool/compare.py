#!/usr/bin/env python3
import csv
from collections import defaultdict
from pathlib import Path
from statistics import median
import sys

def read(f):
    q=defaultdict(dict)
    for r in csv.DictReader(Path(f).open()):
        k=(r["file"],r["seed"])
        assert r["arm"] not in q[k]
        q[k][r["arm"]]=r
    rows=list(q.values())
    assert rows and all(set(rows[0])==set(x) for x in rows)
    assert len({v["deck_sha"] for r in rows for v in r.values()})==1
    return rows

def pair(q,a,b):
    x=[int(r[a]["score"]) for r in q];y=[int(r[b]["score"]) for r in q]
    d=[v-u for u,v in zip(x,y,strict=True)]
    rel=[v/u-1 for u,v in zip(x,y,strict=True)]
    k=min(range(len(rel)),key=rel.__getitem__)
    print(f"  {a} -> {b}: {sum(x):,} -> {sum(y):,} points ({sum(y)/sum(x)-1:+.5%}), "
          f"{sum(z>0 for z in d)}W {sum(z==0 for z in d)}T {sum(z<0 for z in d)}L, "
          f"median Δ={median(d):+,.1f}, extremes={min(d):+,}/{max(d):+,}, "
          f"worst={rel[k]:+.5%} seed={q[k][a]['seed']}")
    left=[int(r[a]["error"]) for r in q];right=[int(r[b]["error"]) for r in q]
    print(f"  sum E: {sum(left):,} -> {sum(right):,} ({sum(right)/sum(left)-1:+.5%}); "
          f"median paired ratio E={median(v/u for u,v in zip(left,right,strict=True)):.6f}; "
          f"median max-pile error {median(int(r[a]['worst']) for r in q):,.1f} -> {median(int(r[b]['worst']) for r in q):,.1f}")

def run():
    total=0;max_wall=0.
    for f in sys.argv[1:]:
        rows=read(f);arms=sorted(rows[0]);total+=len(rows)*len(arms)
        print(f"[{Path(f).stem}] {len(rows)} cases / {len(rows)*len(arms)} verified official+independent outputs")
        for a in arms:
            rs=[r[a] for r in rows]
            col=lambda k:sum(int(r[k] or 0) for r in rs)
            t=[float(r["seconds"]) for r in rs];max_wall=max(max_wall,max(t))
            print(f"  {a}: mean score={col('score')/len(rs):,.2f}, mean E={col('error')/len(rs):,.2f}, "
                  f"used fine cards avg={col('fine_used')/len(rs):.2f}, "
                  f"counts 0..4: {[col(f'k{i}') for i in range(5)]}, wall sum={sum(t):.7f}s max={max(t):.7f}s")
            if rs[0]["old"]:
                print("   "+", ".join(f"{k}={col(k):,}" for k in "pairs swaps variable_tests variable grow shrink climb kicks resets".split()))
        for a,b in (("legacy","warm"),("warm","fixed"),("legacy","flexible"),("fixed","flexible")):
            if a in arms and b in arms:pair(rows,a,b)
    print(f"All verified solver outputs={total}, max tester-inclusive wall={max_wall:.8f}s")
if __name__=="__main__":run()
