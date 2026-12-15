#!/usr/bin/env python3
import csv
from collections import defaultdict
from pathlib import Path
from statistics import median
import sys

def grouped(p):
    a=defaultdict(dict)
    for r in csv.DictReader(Path(p).open()):
        key=r["file"],r["seed"]
        assert r["arm"] not in a[key]
        a[key][r["arm"]]=r
    d=list(a.values())
    assert d and all(set(x)==set(d[0]) for x in d)
    for r in d:assert len({x["input_sha"] for x in r.values()})==1
    return d

def compare(d,a,b):
    x=[e[a] for e in d];y=[e[b] for e in d]
    ix=[int(e["score"]) for e in x];iy=[int(e["score"]) for e in y]
    delta=[v-u for u,v in zip(ix,iy,strict=True)]
    pct=[(v-u)/u for u,v in zip(ix,iy,strict=True)]
    min_ix=pct.index(min(pct))
    aa,bb=sum(ix),sum(iy)
    def survival(side,key):
        return sum(float(e[key]) for e in side)/len(side)
    print(f"  {a} -> {b}: {aa:,} -> {bb:,}, {bb/aa-1:+.5%}; "
          f"{sum(i>0 for i in delta)}W {sum(i==0 for i in delta)}T {sum(i<0 for i in delta)}L, "
          f"median delta {median(delta):+g}, extremes {min(delta):+}/{max(delta):+}, "
          f"worst {min(pct):+.5%} seed={x[min_ix]['seed']}, "
          f"ceiling-gap closing {(bb-aa)/(len(d)*1000000-aa):+.5%}")
    print("  mean survival checkpoints: "+
          ", ".join(f"{s[-2:]}% {survival(x,s):.6f}->{survival(y,s):.6f}" for s in
                    ("survival25","survival50","survival75","survival90")))

def main():
    total=0;mx=0.
    for file in sys.argv[1:]:
        d=grouped(file);arms=set(d[0]);total+=len(d)*len(arms)
        print(f"[{Path(file).stem}] {len(d)} cases / {len(d)*len(arms)} official+independent outputs")
        for a in sorted(arms):
            s=[r[a] for r in d];wall=[float(e["wall_s"]) for e in s];mx=max(mx,max(wall))
            print(f"  {a}: score={sum(int(e['score']) for e in s):,} min={min(int(e['score']) for e in s):,} "
                  f"wall sum={sum(wall):.6f}s median={median(wall):.6f}s max={max(wall):.6f}s")
            if s[0]["ref"]:
                cols="sweeps cut w2 w4 p2 p4 accept2 accept4 escape4 moved34 gain gain4 gain_escape".split()
                print("   "+", ".join(f"{k}={sum(float(r[k]) for r in s):,.6g}" for k in cols))
        if {"incumbent","fast_init"}<=arms:
            assert all(r["incumbent"]["output_sha"]==r["fast_init"]["output_sha"] for r in d)
            print("  Frozen incumbent and pointer-kernel versions: all output bytes identical.")
        if {"adjacent","four"}<=arms and d[0]["adjacent"]["signature"]:
            assert all(r["adjacent"]["signature"]==r["four"]["signature"] and r["adjacent"]["ref"]==r["four"]["ref"]==r["incumbent"]["score"] for r in d)
            print("  Equal common initial route signatures and scores in all cases.")
        for a,b in (("incumbent","adjacent"),("incumbent","four"),("adjacent","four")):
            if {a,b}<=arms:compare(d,a,b)
    print(f"All verified solver outputs={total}, max wall={mx:.8f}s")
if __name__=="__main__":main()
