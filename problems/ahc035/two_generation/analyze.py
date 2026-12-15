#!/usr/bin/env python3
"""Report paired uncertainty and stage changes from saved test results."""
import argparse
import csv
import json
from pathlib import Path
import random
from statistics import mean

def interval(values):
    # Descriptive case-resampling intervals, not independent per-turn data.
    rng=random.Random(353523)
    draws=sorted(mean(rng.choices(values,k=len(values))) for _ in range(20000))
    return [draws[500],draws[-501]]

def study(path):
    curves={}
    with path.open() as f:
        for r in csv.DictReader(f):
            curves.setdefault(r["seed"],{})[r["arm"]]=r
    ans={}
    for x,y in (("prior","one"),("prior","two"),("long","two"),("one","two"),("prior","bare")):
        if not all(x in a and y in a for a in curves.values()):continue
        q=[(a[x],a[y]) for a in curves.values()]
        diffs=[int(b["score"])-int(a["score"]) for a,b in q]
        d9=[int(b["t9"])-int(a["t9"]) for a,b in q]
        dc=[int(b["final_ceiling"])-int(a["final_ceiling"]) for a,b in q]
        examples=[dict(seed=b["seed"],score_from=int(a["score"]),score_to=int(b["score"]),
                       t9_from=int(a["t9"]),t9_to=int(b["t9"])) for a,b in q
                  if int(b["score"])>int(a["score"]) and int(b["t9"])<int(a["t9"])]
        ans[y+"_vs_"+x]=dict(mean=mean(diffs),bootstrap95=interval(diffs),next_best_delta=mean(d9),
                             final_ceiling_delta=mean(dc),wins_with_smaller_child_max=examples)
    return ans

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("csv",type=Path)
    a=p.parse_args()
    print(json.dumps(study(a.csv),indent=2))
