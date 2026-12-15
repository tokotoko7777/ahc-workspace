#!/usr/bin/env python3
"""Aggregate only the same cases, retaining absolute score, turns and tails."""
from __future__ import annotations
import argparse,csv,json,statistics
from collections import defaultdict
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument("results",type=Path)
a=p.parse_args()
metrics=("score","attacks","hands","weapon_hits","unlock_depth","early_hands","spent_weapons",
         "proposals","scored","adjacent","backward","cycle","rebased","repairs","repair_accept",
         "visits","reheats","cut_searches","cut_options","cut_gain")
def summary(name):
    d=defaultdict(dict)
    with (a.results/name).open() as f:
        for r in csv.DictReader(f):
            assert r["seed"] not in d[r["arm"]]
            d[r["arm"]][r["seed"]]=r
    assert len({frozenset(x) for x in d.values()})==1,"not paired"
    n=len(next(iter(d.values())))
    by_arm={}
    for k,v in d.items():
        row=list(v.values())
        by_arm[k]={f"sum_{x}":sum(int(r.get(x) or 0) for r in row) for x in metrics}
        by_arm[k]|=dict(max_wall=max(float(r["wall"]) for r in row),
            median_wall=statistics.median(float(r["wall"]) for r in row),count=len(row))
    pairs={}
    for test in d:
        for base in d:
            if test==base:continue
            pair=[]
            for seed,x in d[test].items():
                t,b=int(x["attacks"]),int(d[base][seed]["attacks"])
                assert t>0 and b>0
                assert int(x["score"])+t==int(d[base][seed]["score"])+b
                pair.append((t/b-1,seed,b,t))
            if test in ("frozen","cut","dag","repaired") and base in ("prior","matched","dag"):
                sum_t=sum(t for _,_,_,t in pair);sum_b=sum(b for _,_,b,_ in pair)
                pairs[test+"_vs_"+base]=dict(attack_rate_change=sum_t/sum_b-1,
                    wins=sum(t<b for _,_,b,t in pair),ties=sum(t==b for _,_,b,t in pair),
                    losses=sum(t>b for _,_,b,t in pair),
                    median_attack_delta=statistics.median(t-b for _,_,b,t in pair),
                    worst=sorted(pair,reverse=True)[:3],best=sorted(pair)[:3])
    return dict(n=n,checked=n*len(d),arms=by_arm,pairs=pairs)
names=("dev-initial","dev-final","primary","bare","sample")
out={s:summary(s+".csv") for s in names}
assert [out[s]["n"] for s in names]==[8,8,20,8,50]
primary=out["primary"]["pairs"]["cut_vs_dag"]
bare=out["bare"]["pairs"]
out["adoption_gate_passed"]=bool(primary["attack_rate_change"]<=-.03 and primary["wins"]>=12
    and primary["worst"][0][0]<=.12 and all(bare["frozen_vs_"+base]["attack_rate_change"]<0 for base in ("matched","dag"))
    and max(arm["max_wall"] for s in names for arm in out[s]["arms"].values())<2)
print(json.dumps(out,indent=2))
