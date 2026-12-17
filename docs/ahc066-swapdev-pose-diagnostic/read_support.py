#!/usr/bin/env python3
"""Derive support counts from saved diagnostic JSON only. Does not reopen any case."""
from collections import Counter
import json
from pathlib import Path
import sys

DIR=((0,1),(1,0),(0,-1),(-1,0))
x=json.loads(Path(sys.argv[1]).read_text())
for v in x["cases"]:
    if v["status"]!="exact_no_shorter_bound": continue
    supports, choices = [], []
    for j, minimum in enumerate(v["prefilter"]["fw"]):
        if minimum==0:continue
        need=[]
        for a in v["anchors"]:
            y,x,d=a["start"];dy,dx,f=a["end"];r,c=DIR[(d+j)%4]
            if (dy-y)*r+(dx-x)*c==minimum:need.append(a)
        if not need: raise ValueError("missing extremal witness")
        occ=sum(a["uses"] for a in need)
        reg=any(a["kind"]=="registration" for a in need)
        supports.append(dict(relative_heading=j,needed_forward=minimum,unique=len(need),copies=occ,
                             registration=reg,example_keys=[a["key"] for a in need][:4]))
        if not reg: choices.append(occ)
    print(json.dumps(dict(case=v["case"],supports=supports,
                          lower_bound_fixed_by_registration=not choices,
                          least_plays_to_remove_to_lower_bound=min(choices) if choices else None),sort_keys=True))

