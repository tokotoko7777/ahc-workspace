#!/usr/bin/env python3
"""Read only the activation counters of the already-published timing table."""
import csv
import json
import re
import sys

d = {}
for row in csv.DictReader(sys.stdin, delimiter="\t"):
    arm,cohort = row["arm"],row["cohort"]
    k = arm+"/"+cohort
    x=d.setdefault(k,dict(rows=0,with_counters=0,rejoined=0,sameBody=0,rows_any_nominal=0))
    x["rows"] += 1
    t=re.search(r"\brejoined (\d+) sameNeck (\d+) sameBody (\d+)\b",row["comment"])
    if t:
        x["with_counters"] += 1
        x["rejoined"] += int(t[1])
        x["sameBody"] += int(t[3])
        x["rows_any_nominal"] += int(int(t[1]) > 0)
assert sum(x["rows"] for x in d.values()) == 60
assert sorted(d) == ["long_neck/time_dense","long_neck/time_natural","old/time_dense","old/time_natural",
                     "shadow/time_dense","shadow/time_natural"]
print(json.dumps(d,sort_keys=True,indent=2))
