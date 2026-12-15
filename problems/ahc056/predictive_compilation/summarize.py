#!/usr/bin/env python3
"""Retain matched raw case comparisons, not conclusions inferred from filenames."""
import argparse,csv,json,statistics
from collections import defaultdict
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument("results",type=Path)
a=p.parse_args()
fields=("score","colors","states","rules","steps","routes","compiles","unused_drop",
        "merge_tries","merge_ok","cascade_ok","extra_unions","direction_conflicts","sweeps","rule_visits")
def collect(file):
    data=defaultdict(dict)
    for r in csv.DictReader((a.results/file).open()):
        arm=data[r["arm"]];assert r["seed"] not in arm
        arm[r["seed"]]=r
    assert len({frozenset(v) for v in data.values()})==1
    report={arm:{f"sum_{x}":sum(int(r.get(x) or 0) for r in rows.values()) for x in fields}
        |{"count":len(rows),"max_wall":max(float(r["solver_seconds"]) for r in rows.values()),
          "median_wall":statistics.median(float(r["solver_seconds"]) for r in rows.values())}
        for arm,rows in data.items()}
    outcomes={}
    for x,rr in data.items():
        for y,pp in data.items():
            if x==y:continue
            paired=[(int(r["score"]),int(pp[k]["score"]),k) for k,r in rr.items()]
            outcomes[x+"_vs_"+y]={"change":sum(u for u,_,_ in paired)/sum(v for _,v,_ in paired)-1,
                "wins":sum(u<v for u,v,_ in paired),"ties":sum(u==v for u,v,_ in paired),
                "losses":sum(u>v for u,v,_ in paired),
                "largest_increase":max((u/v-1,k,u,v) for u,v,k in paired),
                "largest_reduction":min((u/v-1,k,u,v) for u,v,k in paired)}
    return {"arms":report,"paired":outcomes,"checks":sum(x["count"] for x in report.values())}
s={k:collect(k+".csv") for k in ("dev-closure","dev-final","primary","bare")}
z=s["primary"]["paired"]["predictive_ties_vs_routes"]
b=s["bare"]["paired"]["new_vs_routes"]
s["gate_passed"]=z["change"]<=-.10 and z["wins"]>=15 and z["largest_increase"][0]<=.10 and b["change"]<0
assert s["primary"]["arms"]["fast"]["count"]==20 and s["bare"]["arms"]["fast"]["count"]==8
print(json.dumps(s,indent=2))
