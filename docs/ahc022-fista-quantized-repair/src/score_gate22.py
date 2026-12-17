#!/usr/bin/env python3
"""Evaluate the precommitted AHC022 unused-v1 gate without refitting."""
import argparse
import csv
import json
import math
from collections import defaultdict
from pathlib import Path
from statistics import mean

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('results',type=Path)
    a=p.parse_args()
    with a.results.open() as f:
        rows=list(csv.DictReader(f))
    cohort=defaultdict(dict)
    arms={"old","shadow","uniform","candidate"}
    for r in rows:
        groups=cohort[r["cohort"]].setdefault(r["file"],{})
        assert r["arm"] in arms and r["arm"] not in groups
        groups[r["arm"]]=r
    assert {k:len(v) for k,v in cohort.items()}=={"natural":63,"stress":24,"low":6}
    assert len(rows)==372
    assert all(set(g)==arms for c in cohort.values() for g in c.values())
    assert all(int(r["absolute"])>0 and int(r["queries"])<=10000 for r in rows)
    assert all(len({r["input_sha256"] for r in g.values()})==1
               for group in cohort.values() for g in group.values())
    wall=max(float(r["wall"]) for r in rows)
    out={"wall_max":wall,"natural":{},"stress":{},"low":{}}
    checks={"wall":wall<=3.75}
    eps=1e-12
    for part in ("natural","stress","low"):
        samples=list(cohort[part].values())
        for k in sorted(arms):
            vals=[g[k] for g in samples]
            out[part][k]={key:sum(int(r[key]) for r in vals)
                         for key in ("absolute","wrong","placement","measure_cost","queries")}
        for control in ("old","shadow","uniform"):
            pairs=[(int(g["candidate"]["absolute"]),int(g[control]["absolute"])) for g in samples]
            ratios=[n/d for n,d in pairs]
            logs=sorted(map(math.log,ratios))
            w=sum(n>d for n,d in pairs)
            t=sum(n==d for n,d in pairs)
            loss=len(pairs)-w-t
            info=dict(geometric_ratio=math.exp(mean(logs)), geometric_drop_best=math.exp(mean(logs[:-1])),
                      worst_ratio=min(ratios), wtl=[w,t,loss], worst_file=samples[ratios.index(min(ratios))]["candidate"]["file"])
            out[part]["vs_"+control]=info
            if part=="natural":
                threshold=1.002 if control=="uniform" else 1.05
                checks["natural_"+control]=info["geometric_ratio"]>=threshold-eps and info["geometric_drop_best"]>1+eps
                if control=="uniform":
                    checks["uniform_non_tie_wins"]=w+loss>0 and w/(w+loss)>=.55-eps
            if control=="old" and part!="low":
                checks[part+"_no_severe_case"]=info["worst_ratio"]>=.8-eps
                checks[part+"_wrong_limit"]=out[part]["candidate"]["wrong"]<=out[part]["old"]["wrong"]+2
                if part=="stress":
                    checks["stress_old"]=info["geometric_ratio"]>=1-eps
    checks["low_identical"]=all(g["candidate"]["output_sha256"]==g["old"]["output_sha256"]
                                for g in cohort["low"].values())
    out.update(checks=checks,passed=all(checks.values()))
    print(json.dumps(out,sort_keys=True,indent=2))
if __name__=="__main__": main()
