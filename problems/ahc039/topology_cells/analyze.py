#!/usr/bin/env python3
"""Summarize fish coverage and shape expansion from the common ledger."""
import argparse
import csv
import json
from pathlib import Path
from statistics import median
p=argparse.ArgumentParser()
p.add_argument("ledger",type=Path)
a=p.parse_args()
with a.ledger.open() as f:
    d={}
    for r in csv.DictReader(f):
        d.setdefault(r["arm"],[]).append(r)
ans={}
for k,l in d.items():
    m=lambda name:median(int(r.get(name) or 0) for r in l)
    ans[k]={"positive":sum(int(r["positive"]) for r in l),"negative":sum(int(r["negative"]) for r in l),
       "median_vertices":m("vertices"),"median_multicolumns":m("multi_x"),"median_multirows":m("multi_y")}
same=d["fine"]
assert [r["seed"] for r in same]==[r["seed"] for r in d["mesh"]]
ans["mesh_neither_axis_simple"]=[r["seed"] for r in d["mesh"] if int(r["multi_x"]) and int(r["multi_y"])]
ans["mesh_top_scores"]=sorted((int(r["score"]),r["seed"]) for r in d["mesh"])[-3:]
print(json.dumps(ans,indent=2))
