#!/usr/bin/env python3
from pathlib import Path
import csv,json,random,sys
P=Path(sys.argv[1]); ar={}
for r in csv.DictReader(P.open()):ar.setdefault(r["arm"],[]).append(r)
base=ar["old1720"]; report={}
for name,rs in ar.items():
 assert all(a["case"]==b["case"] and a["input_sha256"]==b["input_sha256"] for a,b in zip(base,rs,strict=True))
 delta=[int(b["moves"])-int(a["moves"]) for a,b in zip(base,rs,strict=True)]
 rng=random.Random(1720)
 s=sorted(sum(rng.choices(delta,k=len(delta))) for _ in range(10000))
 report[name]=dict(cases=len(delta),delta=sum(delta),paired_case_resampling95=[s[249],s[9749]],
    repair_reduced_moves=sum(int(r.get("rescue_gain") or 0) for r in rs),
    repair_improved_cases=sum(int(r.get("rescue_gain") or 0)>0 for r in rs),
    complete_rollouts=sum(int(r["samples"]) for r in rs))
print(json.dumps(report,indent=2))
