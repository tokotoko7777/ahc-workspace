#!/usr/bin/env python3
import csv
from pathlib import Path
from statistics import median
import sys

def load(name):
    a={}
    for r in csv.DictReader(Path(name).open()):
        k=(r["file"],r["seed"])
        assert r["arm"] not in a.setdefault(k,{})
        a[k][r["arm"]]=r
    return a

def C(rows,field):
    return sum(int(x[field]) for x in rows if x[field]!="")

def analyze(name,a,x,y):
    A,B=[z[x] for z in a],[z[y] for z in a]
    u,v=C(A,"length"),C(B,"length")
    b=[int(z["length"])-int(q["length"]) for q,z in zip(A,B,strict=True)]
    r=[int(z["length"])/int(q["length"])-1 for q,z in zip(A,B,strict=True)]
    w,t,l=sum(d<0 for d in b),sum(d==0 for d in b),sum(d>0 for d in b)
    print(f"{name} {x} -> {y}: {len(a)} cases {u:,} -> {v:,} ({v/u-1:+.6%}) "
          f"{w}W {t}T {l}L medDiff={median(b):g} extremeDiff={min(b)}/{max(b)} "
          f"min/max ratio change={min(r):+.6%}/{max(r):+.6%}")
    print(f"   worst case {A[r.index(max(r))]['file']}, seed={A[r.index(max(r))]['seed']}, "
          f"max {max(float(z['wall_s']) for z in A):.7f} / {max(float(z['wall_s']) for z in B):.7f} s, "
          f"queries {C(A,'queries')} / {C(B,'queries')}, fixed min {C(A,'true_fixed_group_min'):,}")
    print(f"   cert: swaps {C(A,'swaps')} / {C(B,'swaps')}, initial rejected {C(A,'initial_rejected')} / "
          f"{C(B,'initial_rejected')}, relays {C(A,'also_rejected')} / {C(B,'also_rejected')}, "
          f"left {C(A,'remaining')} / {C(B,'remaining')}, checks {C(A,'proofs_checked')} / {C(B,'proofs_checked')}, "
          f"projection sweeps {C(A,'extra_sweeps')}/{C(B,'extra_sweeps')}, max "
          f"{max((int(z['extra_sweeps']) for z in A if z['extra_sweeps']),default=0)}/"
          f"{max((int(z['extra_sweeps']) for z in B if z['extra_sweeps']),default=0)}")
    if all(z["arm_diag"] for z in B):
        fields=[z["arm_diag"].split()[1:] for z in B]
        p,tail,f,g = [sum(map(int,col)) for col in zip(*fields,strict=True)]
        print(f"   targeted {f}/{tail} tail, prefix {p}, excluded target edge {g}/{f}")
    return u,v,w,t,l

def main():
    total=0
    top=0
    for filename in sys.argv[1:]:
        rows=load(filename)
        a=list(rows.values())
        label=Path(filename).stem
        nmerges=sum(len(x) for x in a)
        total+=nmerges
        top=max(top,max(float(q["wall_s"]) for x in a for q in x.values()))
        name=set(a[0])
        print(f"[{label}] {nmerges} outputs")
        if {"saved","old","extra","cert"}<=name:
            assert all(x["saved"]["length"]==x["old"]["length"] for x in a)
            analyze(label,a,"saved","extra")
            u,v,w,t,l=analyze(label,a,"saved","cert")
            exact=C([x["saved"] for x in a],"true_fixed_group_min")
            if u!=exact:
                print(f"   gap closed among same fixed groups {(u-v)/(u-exact):.4%}")
            analyze(label,a,"extra","cert")
            assert l==0
        elif {"standard","focused"}<=name:
            analyze(label,a,"standard","focused")
        elif {"saved","cert","focused"}<=name:
            analyze(label,a,"saved","cert")
            analyze(label,a,"cert","focused")
            analyze(label,a,"saved","focused")
        else:
            raise ValueError(name)
    print(f"Total checked solver outputs={total}, max wall={top:.7f}s")

if __name__=="__main__":
    main()
