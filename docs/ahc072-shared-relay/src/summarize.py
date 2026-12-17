#!/usr/bin/env python3
"""Use the original fixed-work gate. Neither choose a candidate nor modify it."""
import csv,sys,collections
from pathlib import Path
p=Path(sys.argv[1]);a=list(csv.DictReader(p.open()))
assert len(a)==40
r=collections.defaultdict(dict)
for x in a:
    r[(x["kind"],x["file"])][int(x["cap"])]=x
assert len(r)==10 and all(sorted(y)==[0,1,2,3]for y in r.values())
scores=lambda q:[int(q[0]["old"]),*(int(q[i]["moves"])for i in range(4))]
M=["old","direct","single","split2","shared3"]
for label in ["ordinary","long","all"]:
    sub=[q for (kind,_),q in r.items()if kind==label or label=="all"]
    assert len(sub)=={"ordinary":6,"long":4,"all":10}[label]
    z=list(map(scores,sub))
    assert all(s[0]>=s[1]>=s[2]>=s[3]>=s[4]for s in z)
    gains=[s[3]-s[4]for s in z]
    print(label,dict(zip(M,map(sum,zip(*z)),strict=True)),f"D>C by {sum(gains)} moves",
          f"W/T/L {sum(g>0 for g in gains)}/{sum(g==0 for g in gains)}/{sum(g<0 for g in gains)}",
          f"without max {sum(gains)-max(gains,default=0)}")
    for k in ["runs","scopes","potential","offered","valid","certified","bfs","states","edges","cpu_us"]:
        print(k,sum(int(q[0][k])for q in sub),end="  ")
    print("",flush=True)
    print("realized three episodes",sum(int(q[3]["three_selection"])for q in sub))
    if label=="all": passed=sum(gains)>=6 and sum(x>0 for x in gains)>=2 and sum(gains)-max(gains)>0
print("FIXED_GATE_PASS",passed)
