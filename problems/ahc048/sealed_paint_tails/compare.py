#!/usr/bin/env python3
from collections import defaultdict
import csv
from pathlib import Path
from statistics import median
import sys

def data(f):
    a=defaultdict(dict)
    for x in csv.DictReader(Path(f).open()):
        key=(x["file"],x["seed"])
        assert x["arm"] not in a[key]
        a[key][x["arm"]]=x
    return list(a.values())

def sumcol(a,k):
    return sum(int(x.get(k,"") or 0) for x in a)

def compare(rows,a,b):
    x=[r[a] for r in rows]
    y=[r[b] for r in rows]
    p,q=sumcol(x,"cost"),sumcol(y,"cost")
    d=[int(v["cost"])-int(u["cost"]) for u,v in zip(x,y,strict=True)]
    ratios=[int(v["cost"])/int(u["cost"])-1 for u,v in zip(x,y,strict=True)]
    w,t,l=sum(v<0 for v in d),sum(v==0 for v in d),sum(v>0 for v in d)
    idx=ratios.index(max(ratios))
    print(f"  {a} -> {b}: {p:,} -> {q:,} ({q/p-1:+.5%}), {w}W {t}T {l}L "
          f"median Δ={median(d):g}, extremes={min(d):+}/{max(d):+}, max case={max(ratios):+.5%} "
          f"(seed {x[idx]['seed']}, D={x[idx]['D']})")

def main():
    max_time=0
    nout=0
    for p in sys.argv[1:]:
        m=data(p); arms=set(m[0])
        assert all(set(z)==arms for z in m)
        n=len(m)*len(arms);nout+=n
        print(f"[{Path(p).stem}] {len(m)} inputs, {n} independent/official scores")
        for a in sorted(arms):
            r=[z[a] for z in m]
            wall=[float(z["wall_s"]) for z in r]
            max_time=max(max_time,max(wall))
            prints=f"cost={sumcol(r,'cost'):,} tubeCost={sum(int(z['D'])*(int(z['pours'])-1000) for z in r):,} "                    f"E={sum(float(z['error']) for z in r):.8f} pours={sumcol(r,'pours'):,} "                    f"ops={sumcol(r,'ops'):,} maxOps={max(int(z['ops']) for z in r):,} "                    f"merges={sumcol(r,'merges'):,} splits={sumcol(r,'splits'):,} fractional={sumcol(r,'fractional_splits'):,} "                    f"policies={sumcol(r,'policies'):,} dynPolicies={sumcol(r,'dynamic_policies'):,} "                    f"maxWall={max(wall):.7f}s medianWall={median(wall):.7f}s"
            print(f"  {a}: {prints}")
            if all(z.get('cost_before_sealing',"") for z in r):
                g=sumcol(r,"cost_before_sealing")-sumcol(r,"cost")
                assert g>=0
                print(f"    in-plan sealed gains {g:,}, links={sumcol(r,'sealed_pairs'):,}, "
                   f"pairsChecked={sumcol(r,'tail_pairs_checked'):,}, timesChecked={sumcol(r,'tail_start_positions'):,}")
        for a,b in (("saved","static3"),("static3","int3"),("static3","split3"),("saved","timed_static"),
                    ("timed_static","timed_split"),("timed_static","timed_sealed")):
            if {a,b}<=arms:
                compare(m,a,b)
                if (a,b)==("timed_static","timed_split"):
                    low=[z for z in m if int(z[a]["D"])<=600]
                    high=[z for z in m if int(z[a]["D"])>600]
                    for t,x in (("D<=600 (post-hoc)",low),("D>600 (post-hoc)",high)):
                        if x:
                            print("    "+t)
                            compare(x,a,b)
    print(f"All verified solver outputs={nout}, max wall={max_time:.7f}s")

if __name__=="__main__":
    main()
