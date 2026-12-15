#!/usr/bin/env python3
from __future__ import annotations
import argparse,csv,json,statistics
from collections import defaultdict
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument("results",type=Path)
a=p.parse_args()
metrics=("cost","score","event_times","integer_times","delta_terms","coord_tries","block_tries","changed_times","changed_blocks",
   "nearest_endpoints","new_group_plans","boundary_tries","boundary_takes","time_restarts","rotations","restart_takes","rotation_takes")
def summary(label):
    d=defaultdict(dict)
    for r in csv.DictReader((a.results/(label+".csv")).open()):
        assert r["seed"] not in d[r["arm"]]
        d[r["arm"]][r["seed"]]=r
    assert len({frozenset(v) for v in d.values()})==1
    arms={}
    for k,v in d.items():
        rows=list(v.values())
        arms[k]={f"sum_{m}":sum(int(r.get(m) or 0) for r in rows) for m in metrics}
        arms[k]|={"count":len(rows),"worst_time":max(float(r["seconds"]) for r in rows),
                   "median_time":statistics.median(float(r["seconds"]) for r in rows)}
    q={}
    for c,vals in d.items():
        for b,comp in d.items():
            if c==b:continue
            pairs=[(int(r["cost"]),int(comp[k]["cost"]),int(r["score"]),int(comp[k]["score"]),k) for k,r in vals.items()]
            q[c+"_vs_"+b]={"cost_rate":sum(x[0] for x in pairs)/sum(x[1] for x in pairs)-1,
              "score_rate":sum(x[2] for x in pairs)/sum(x[3] for x in pairs)-1,
              "wins":sum(x[2]>x[3] for x in pairs),"ties":sum(x[2]==x[3] for x in pairs),
              "losses":sum(x[2]<x[3] for x in pairs),
              "worst":max((x/b-1,s,y-xscore,x,b) for x,b,xscore,y,s in pairs),
              "median_cost_delta":statistics.median(x-b for x,b,_,_,_ in pairs)}
    return dict(checks=sum(r["count"] for r in arms.values()),arms=arms,paired=q)
r={k:summary(k) for k in ("dev-final","primary","bare","sample")}
g=r["primary"]["paired"]["rotate_vs_perturb"]
r["adoption_gate_passed"]=(g["cost_rate"]<=-.02 and g["wins"]>=14 and g["worst"][0]<=.1 and
  all(r["bare"]["paired"]["frozen_vs_"+a]["cost_rate"]<0 and r["bare"]["paired"]["frozen_vs_"+a]["score_rate"]>0
      for a in ("matched","perturb")))
print(json.dumps(r,indent=2))
