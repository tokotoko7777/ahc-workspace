#!/usr/bin/env python3
"""EH comparison of simultaneous leaf release, with/without the one ancestor."""
import argparse
import json
from pathlib import Path
from statistics import median
import bench

def take(data):
    return dict(cases=len(data),score=sum(x["score"] for x in data),
                initial=sum(25*x["initial"] for x in data),
                max_wall=max(x["seconds"] for x in data),
                median_wall=median(x["seconds"] for x in data),
                early=sum(x["early"] for x in data),
                **{k:sum(x[k] for x in data) for k in bench.FIELDS[3:]})

def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path)
    p.add_argument("work",type=Path)
    a=p.parse_args()
    work,tools=a.work.resolve(),a.tools.resolve()
    bench.SETS={"dev":4,"holdout":12,"bare":4}
    names=("pinned","released")
    prior=map(int,Path(__file__).resolve().with_name("v1-seeds.txt").read_text().split())
    inputs=bench.make_cases(tools,work,tag="c2",prior=prior)
    rows=[]
    smoke=[]
    for i,row in enumerate(inputs):
        case=(work/"in"/row["file"]).read_bytes()
        if row["cohort"]=="bare":
            checked=bench.run_case(tools,work,case,row,"bare")
            smoke.append(checked);bench.save_csv(work/"bare.csv",smoke)
            print("BARE",row["seed"],row["d"],checked["score"],checked["seconds"],flush=True)
            continue
        r={}
        for arm in names[::1 if i%2==0 else -1]:
            r[arm]=bench.run_case(tools,work,case,row,arm)
        x,y=(r[n] for n in names)
        assert x["initial"]==y["initial"] and x["shared"]==y["shared"]
        rows.extend((x,y))
        bench.save_csv(work/"results.csv",rows)
        print(row["cohort"],row["d"],x["initial"]*25,x["score"],y["score"],
              x["seconds"],y["seconds"],x["gate_accepted"],y["gate_accepted"],
              y["gate_usable"],y["opened_tasks"],flush=True)
    report={}
    for group in ("dev","holdout"):
        old,new=([x for x in rows if x["arm"]==k and x["cohort"]==group] for k in names)
        delta=[y["score"]-x["score"] for x,y in zip(old,new,strict=True)]
        report[group]=dict(
            pinned=take(old),released=take(new),
            wtl=[sum(d>0 for d in delta),sum(d==0 for d in delta),sum(d<0 for d in delta)],
            sum_delta=sum(delta),median_delta=median(delta),min_delta=min(delta),
            max_delta=max(delta),opened_cases=sum(y["opened_tasks"]>0 for y in new),
            by_d={k:sum(d for y,d in zip(new,delta,strict=True) if y["d"]==k) for k in range(1,5)},
            losses=[dict(seed=y["seed"],d=y["d"],delta=d,
                         pinned_accept=x["gate_accepted"],released_accept=y["gate_accepted"],
                         released_usable=y["gate_usable"],opened=y["opened_tasks"])
                    for x,y,d in zip(old,new,delta,strict=True) if d<0])
    report["bare"]=dict(cases=len(smoke),max_wall=max(x["seconds"] for x in smoke),
                       score=sum(x["score"] for x in smoke))
    (work/"summary.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report,indent=2),flush=True)

if __name__=="__main__":
    main()
