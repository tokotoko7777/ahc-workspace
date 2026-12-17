#!/usr/bin/env python3
"""Check recorded existing candidate/witness only; no new interaction or grade."""
from hashlib import sha256
import json
from pathlib import Path
import sys

old=Path(sys.argv[1])
stage=Path(__file__).resolve().parents[1]
findings=json.loads((stage/"evidence/STATIC_FINDINGS.json").read_text())
five=findings["static_natural_prefix"]
strict=[x for x in five if x["difference_bounds"][0]>0]
assert len(five)==5 and all(x["leave_degree_q0"]==1 for x in five) and len(strict)==1
v=strict[0]
assert v["slot"]==4 and v["leave"]==90 and v["q0"]==276 and v["later_query_same_alternative"]==[322]
d=old/"evidence/reference/0003"
t=[json.loads(x) for x in (d/"tape.jsonl").read_text().splitlines()]
g=set(v["new_group"])
canon=lambda edges: sorted(tuple(sorted(edge)) for edge in edges)
T=canon(v["alternateMST"])
reply=lambda i: canon([tuple(map(int,l.split())) for l in t[i-1]["response"].splitlines()])
q=lambda i: tuple(sorted(map(int,t[i-1]["query"].split()[2:])))
assert g<=set(q(66)) and g<=set(q(182))
assert [e for e in reply(66) if set(e)<=g]==[e for e in reply(182) if set(e)<=g]==T
assert tuple(sorted(g))==q(322) and reply(322)==T
j=json.loads((old/"evidence/observer/0003/stderr.raw").read_text().split("AHC045OBS ",1)[1])
p=(old/"public/0003.txt").read_text().splitlines()
sizes=list(map(int,p[1].split()))
raw=(d/"stdout.raw").read_text().splitlines()
i=raw.index("!")+1
groups=[];trees=[]
for k in sizes:
    groups.append(set(map(int,raw[i].split())))
    trees.append(canon(tuple(map(int,w.split())) for w in raw[i+1:i+k]));i+=k
assert i==len(raw)
assert groups[j["q0_group"]]==g and trees[j["q0_group"]]==T and groups[j["group_a"]]=={90}
result=dict(slot=4,q0_serial=276,prior_witnesses=[66,182],old_later_same_group_query=322,
            old_total_queries=len(t),official_query_cap=int(j["Q"]),unused_in_this_log=int(j["Q"])-len(t),
            group=sorted(g),canonical_tree=T,same_edges_asserted=True,
            is_estimate_not_grade=True,prior_readback_sha=sha256((old/"SHA256SUMS").read_bytes()).hexdigest())
print(json.dumps(result,indent=2,sort_keys=True))
