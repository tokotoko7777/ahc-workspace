#!/usr/bin/env python3
"""A simple lower bound for the fixed reference transfers and cell event order.
No collision, carrying capacity, idle congestion, or crane assignment in the
critical-path bound; these constraints can only increase true turns."""
import argparse
import csv
from pathlib import Path

def bound(lines):
    n=5
    pos=[(i,0) for i in range(n)]
    picked=[None]*n
    last={}
    edge=dict(U=(-1,0),D=(1,0),L=(0,-1),R=(0,1))
    workload=count=crit=0
    for t in range(max(map(len,lines))):
        for i,p in enumerate(pos):
            cmd=lines[i][t] if t<len(lines[i]) else "."
            if cmd==".":
                continue
            if cmd in edge:
                d=edge[cmd]
                pos[i]=(p[0]+d[0],p[1]+d[1])
            elif cmd=="B":
                pos[i]=None
            elif cmd=="P":
                # At least this many horizontal moves from any initial x=0.
                lo=max(last.get(p,-1)+1,p[1])
                picked[i]=(p,lo)
                last[p]=lo
                assert lo<=t
            else:
                assert cmd=="Q"
                old,lo=picked[i]
                travel=abs(p[0]-old[0])+abs(p[1]-old[1])
                last[p]=max(last.get(p,-1)+1,lo+travel+1)
                assert last[p]<=t
                crit=max(crit,last[p]+1)
                workload+=travel+2
                count+=1
                picked[i]=None
    assert picked==[None]*n
    return count,crit,(workload+n-1)//n

def main():
    p=argparse.ArgumentParser()
    p.add_argument("run",type=Path)
    p.add_argument("cohort",choices=["dev","holdout"])
    a=p.parse_args()
    with (a.run/"cases.csv").open() as f:cases=[r for r in csv.DictReader(f) if r["cohort"]==a.cohort]
    with (a.run/(a.cohort+".csv")).open() as f: actual=list(csv.DictReader(f))
    out=[]
    for c in cases:
        src=a.run/(c["file"]+".prior.out")
        count,critical,work=bound(src.read_text().splitlines())
        row=dict(cohort=c["cohort"],seed=c["seed"],task_count=count,event_path=critical,
                 handling_work=work,combined=max(critical,work))
        for x in actual:
            if x["seed"]!=c["seed"] or x["arm"]=="serial":continue
            assert int(x["presses"])==count and int(x["turns"])>=row["combined"],x
            row[x["arm"]]=int(x["turns"])
        out.append(row)
    with (a.run/(a.cohort+"-lb.csv")).open("w",newline="") as f:
        w=csv.DictWriter(f,list(out[0]),lineterminator="\n")
        w.writeheader();w.writerows(out)
    print(a.cohort,"sum of lower bounds",sum(r["combined"] for r in out))
if __name__=="__main__":
    main()
