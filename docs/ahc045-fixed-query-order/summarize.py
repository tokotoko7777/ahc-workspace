#!/usr/bin/env python3
"""Numeric comparison of additive question counts, not scores or time."""
from pathlib import Path
import json,sys
path=Path(sys.argv[1] if len(sys.argv)>1 else "OUT.txt")
rows=[]
for line in path.read_text().splitlines():
    tag,*r=line.split()
    r=list(map(int,r))
    if tag=="scene":
        rows.append(dict(bank=r[0],seed_index=r[1],kind=r[2],L=r[3],hard=r[4],arms=[]))
    else:
        assert tag=="arm" and r[0]==len(rows[-1]["arms"])
        rows[-1]["arms"].append(r[1:])
assert len(rows)==192 and all(len(x["arms"])==7 for x in rows)
assert len({(x["bank"],x["seed_index"]) for x in rows})==192
def one(rr):
    a=[sum(x["arms"][k][0] for x in rr) for k in range(7)]
    hard=sum(512*x["hard"] for x in rr)
    assert all(v<=hard for v in a)
    return dict(scenes=len(rr),worlds=512*len(rr),hard_budget=hard,real_q=a,
              any_order_vs_first_256_pct=100*(a[2]/a[1]-1),
              stationary_vs_any_pct=100*(a[3]/a[2]-1),conditional_256_vs_any_pct=100*(a[5]/a[2]-1),
              scene_wtl_any_vs_first=[sum(sign*(x["arms"][2][0]-x["arms"][1][0])>0 for x in rr)
                                      if sign else sum(x["arms"][2][0]==x["arms"][1][0] for x in rr)
                                      for sign in [-1,0,1]],
              worst_scene_overrun_any_vs_first=max(x["arms"][2][0]-x["arms"][1][0] for x in rr))
out={"all":one(rows),"ordinary":one([x for x in rows if x["kind"]==0])}
for bank in range(2):out[f"bank{bank}"]=one([x for x in rows if x["bank"]==bank])
print(json.dumps(out,indent=2,sort_keys=True))
