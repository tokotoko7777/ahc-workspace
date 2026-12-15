#!/usr/bin/env python3
import csv,sys
from collections import defaultdict
from pathlib import Path
from statistics import median

def data(f):
    g=defaultdict(dict)
    for r in csv.DictReader(Path(f).open()):
        k=r["file"],r["seed"];assert r["arm"] not in g[k]
        g[k][r["arm"]]=r
    rows=list(g.values())
    assert rows and all(set(rows[0])==set(x) for x in rows)
    assert len({v["deck_sha"] for r in rows for v in r.values()})==1
    return rows

def pair(rows,a,b):
    x=[int(z[a]["score"]) for z in rows];y=[int(z[b]["score"]) for z in rows]
    A=[int(z[a]["error"]) for z in rows];B=[int(z[b]["error"]) for z in rows]
    d=[v-u for u,v in zip(x,y,strict=True)]
    rel=[v/u-1 for u,v in zip(x,y,strict=True)]
    k=min(range(len(rel)),key=rel.__getitem__)
    worst_a=median(int(z[a]["worst"]) for z in rows)
    worst_b=median(int(z[b]["worst"]) for z in rows)
    print(f"  {a} -> {b}: {sum(x):,} -> {sum(y):,} points ({sum(y)/sum(x)-1:+.5%}), "
          f"{sum(e>0 for e in d)}W {sum(e==0 for e in d)}T {sum(e<0 for e in d)}L; "
          f"median Δ={median(d):+,.1f}, worst={rel[k]:+.5%} seed={rows[k][a]['seed']}; "
          f"sum E {sum(A):,}->{sum(B):,} ({sum(B)/sum(A)-1:+.5%}), "
          f"median max-pile error {worst_a:,.1f}->{worst_b:,.1f}")

def run():
    num=0;top=0.
    for f in sys.argv[1:]:
        q=data(f);arms=sorted(q[0]);n=len(q);num+=len(arms)*n
        print(f"[{Path(f).stem}] {n} cases, {len(arms)*n} official+independent outputs")
        for a in arms:
            rows=[x[a] for x in q]
            count=lambda k:sum(int(r[k] or 0) for r in rows)
            t=[float(r["seconds"]) for r in rows];top=max(top,max(t))
            print(f"  {a}: mean score={count('score')/n:,.1f}, mean E={count('error')/n:,.1f}, "
                  f"fine used avg={count('fine_used')/n:.2f}, k0..k4={[count(f'k{i}') for i in range(5)]}, "
                  f"wall sum={sum(t):.6f}s max={max(t):.6f}s")
            if rows[0]["old"]:
                print("   "+", ".join(f"{c}={count(c):,}" for c in
                            "attempts accepted penult both beyond scans cache builds resets gain gain_beyond finepairs vartests".split()))
        for a,b in (("warm","only"),("v1","fine"),("v1","cross"),("fine","cross"),("v1","bare_cross"),("bare_fine","bare_cross")):
            if a in arms and b in arms:pair(q,a,b)
    print(f"All verified solver outputs={num}, max tester-inclusive wall={top:.8f}s")
if __name__=="__main__":run()
