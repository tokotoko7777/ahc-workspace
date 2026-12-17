#!/usr/bin/env python3
import collections,csv,sys
from pathlib import Path
p=Path(sys.argv[1]); rows=list(csv.DictReader(p.open()));a=collections.defaultdict(dict)
for r in rows:a[(r["group"],r["id"])][int(r["arm"])]=r
valid=len(rows)==56 and len(a)==14 and all(len(s)==4 for s in a.values()) and all(
    r["validation"]=="official+independent" for r in rows)
print("valid",valid)
if not valid:sys.exit(1)
rows=list(a.values())
active=[q for q in rows if q[2]["eligible"]=="1"]
score=lambda q: int(q["score"])
timed=max(int(r["wall_ns"])for q in rows for r in q.values())
wall_ok=timed<=2_600_000_000
cert=sum(int(q[2]["certified_gain"])>0 for q in active)
evidence_ok=len(active)>=6 and cert>=3
print("wall",timed,wall_ok,"active",len(active),"strict certificates",cert,evidence_ok)
pass_=wall_ok and evidence_ok
for arm in (0,1,3):
    gains=[score(q[arm])-score(q[2])for q in active]
    old=sum(score(q[arm])for q in active)
    less=sum(gains)-max(gains,default=0)
    beats=sum(g>0 for g in gains)
    local_ok=bool(active) and sum(gains)*200>=old and less>0 and beats>=3
    pass_&=local_ok
    print("active",arm, "old",old,"candidate",old-sum(gains),
          "W/T/L",beats,sum(g==0 for g in gains),sum(g<0 for g in gains),
          "without_best",less,"pass",local_ok)
    for group in ("normal","tight","dense","saturated"):
        sub=[q for q in rows if q[2]["group"]==group]
        before=sum(score(q[arm])for q in sub)
        after=sum(score(q[2])for q in sub)
        ok=200*after<=201*before
        print(group,"vs",arm,before,after,"area", sum(int(q[arm]["area"])for q in sub),sum(int(q[2]["area"])for q in sub),
              "h",sum(int(q[arm]["h"])for q in sub),sum(int(q[2]["h"])for q in sub),
              "v",sum(int(q[arm]["v"])for q in sub),sum(int(q[2]["v"])for q in sub),"pass",ok)
        pass_&=ok
    worse=max(((score(q[2])-score(q[arm]))/max(1,score(q[arm])),q[2]["group"],q[2]["id"],
               score(q[2])-score(q[arm]),score(q[arm]))for q in rows)
    cap_viol=[(q[2]["group"],q[2]["id"],score(q[2])-score(q[arm])) for q in rows if
        100*(score(q[2])-score(q[arm]))>max(120000,3*score(q[arm])) if arm==1] if arm==1 else [
        (q[2]["group"],q[2]["id"],score(q[2])-score(q[arm])) for q in rows
            if 100*(score(q[2])-score(q[arm]))>max(100000,2*score(q[arm]))]
    print("worst",arm,worse,"violations",cap_viol)
    pass_&=not cap_viol
print("PILOT_GATE_PASS",pass_)
sys.exit(not pass_)
