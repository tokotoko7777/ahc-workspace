#!/usr/bin/env python3
"""How much of the fixed-plan gain survived the equal-time search budget?"""
import argparse
from collections import Counter
import csv
import json
from pathlib import Path

p=argparse.ArgumentParser()
p.add_argument("work",type=Path)
a=p.parse_args()
with (a.work/"holdout.csv").open() as f:
    by={}
    for r in csv.DictReader(f):
        by.setdefault(r["seed"],{})[r["arm"]]=r
assert len(by)==20
s=lambda r:int(r["score"])
out={}
out["case_wise_legacy_or_control_minimum"]=sum(min(s(q["legacy"]),s(q["control"])) for q in by.values())
out["case_wise_oracle_is_not_one_runnable_arm"]=True
out["end_to_end_losses"]=[]
out["before_polish_deltas"]=dict(Counter(
    "lost_from_less_beam" if int(q["joint"]["before"])>s(q["control"]) else
    "same" if int(q["joint"]["before"])==s(q["control"]) else "another_plan"
    for q in by.values()))
for seed,q in by.items():
    if s(q["joint"])>s(q["control"]):
        out["end_to_end_losses"].append(dict(seed=seed,N=int(q["joint"]["n"]),V=int(q["joint"]["v"]),
            control=s(q["control"]),candidate_before=int(q["joint"]["before"]),candidate=s(q["joint"]),
            fixed_rewrite=s(q["rewrite"]),legacy=s(q["legacy"])))
out["subgroups_by_V"]={}
for x,y in [(5,8),(9,15)]:
    z=[q for q in by.values() if x<=int(q["joint"]["v"])<=y]
    out["subgroups_by_V"][f"{x}-{y}"]=dict(n=len(z),**{
         name:sum(s(q[name]) for q in z) for name in ("legacy","control","anchors","rewrite","joint")})
print(json.dumps(out,indent=2))
