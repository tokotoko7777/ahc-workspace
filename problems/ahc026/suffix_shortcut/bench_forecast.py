#!/usr/bin/env python3
"""Real future-destination replan vs old operation plus identical adaptive tail."""
import argparse
import csv
import json
from pathlib import Path
import re
from statistics import median
from time import perf_counter
import subprocess
import bench

STATS=("base","prefix_signature","fixed","raw_best","witnessed","alternate","late","blocked",
       "planned","tested","positive","incumbent_updates","macro_win","evals","rollouts",
       "late_rollouts","op_cap","deadline","fallback","proposal_signature")
ARMS=("restarts","same","future")

def scored(tools,work,row,arm):
    inp=work/"in"/row["file"]
    data=inp.read_bytes()
    t=perf_counter()
    r=subprocess.run([work/arm],input=data,capture_output=True,timeout=3)
    sec=perf_counter()-t
    assert r.returncode==0 and sec<2, (row,arm,sec,r.stderr[:200])
    actual=bench.replay(data,r.stdout)
    fp=work/(row["file"]+"."+arm+".out")
    fp.write_bytes(r.stdout)
    def official(out,score):
        p=subprocess.run([tools/"target/release/vis",inp,out],check=True,
                         stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=8,cwd=work)
        assert re.fullmatch(rb"Score = "+str(score).encode()+rb"\s*",p.stdout),p.stdout
    official(fp,actual["score"])
    z=dict(cohort=row["cohort"],seed=row["seed"],arm=arm,**actual,seconds=round(sec,6),
           output_sha256=bench.sha(r.stdout))
    if arm=="bare":
        assert not r.stderr
        return z
    first,_,old=r.stderr.partition(b"\n")
    m=re.fullmatch(rb"FORECAST "+rb" ".join([rb"(\d+)"]*len(STATS)),first)
    assert m,first
    z.update(zip(STATS,map(int,m.groups()),strict=True))
    assert z["energy"]<=z["base"] and not z["op_cap"] and not z["fallback"]
    if arm=="restarts":
        assert z["tested"]==0 and z["fixed"]==z["base"] and not old
        z.update(fixed_score=10000-z["fixed"],fixed_moves=0,fixed_moved_boxes=0,fixed_hash="")
    else:
        local=bench.replay(data,old)
        assert z["fixed"]==local["energy"] and actual["energy"]<=local["energy"]<=z["base"]
        fp=work/(row["file"]+"."+arm+".fixed")
        fp.write_bytes(old)
        official(fp,local["score"])
        z.update(fixed_score=local["score"],fixed_moves=local["moves"],
                 fixed_moved_boxes=local["moved_boxes"],fixed_hash=bench.sha(old))
    return z

def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path)
    p.add_argument("work",type=Path)
    p.add_argument("earlier",type=Path)
    a=p.parse_args()
    tools,work=a.tools.resolve(),a.work.resolve()
    with a.earlier.open() as f:prior=list(csv.DictReader(f))
    bench.COHORT={"dev":4,"holdout":12,"bare":4}
    forms=bench.generate(tools,work,tag="f2",older=[int(r["seed"]) for r in prior])
    assert {r["input_sha256"] for r in forms}.isdisjoint(r["input_sha256"] for r in prior)
    cases=[];bare=[]
    for i,row in enumerate(forms):
        if row["cohort"]=="bare":
            x=scored(tools,work,row,"bare")
            bare.append(x);bench.save(work/"bare.csv",bare)
            print("BARE",row["seed"],x["score"],x["seconds"],flush=True)
            continue
        v={}
        for j in range(len(ARMS)):
            arm=ARMS[(i+j)%len(ARMS)]
            v[arm]=scored(tools,work,row,arm)
        assert len({z["base"] for z in v.values()})==len({z["prefix_signature"] for z in v.values()})==1
        for field in ("witnessed","alternate","late","blocked","planned","tested","proposal_signature"):
            assert v["same"][field]==v["future"][field],v
        assert v["same"]["tested"]==v["same"]["planned"]
        cases.extend(v[a] for a in ARMS)
        bench.save(work/"results.csv",cases)
        print(row["cohort"],row["index"],row["seed"],
              " ".join(f'{a}={v[a]["score"]}/{v[a]["seconds"]}' for a in ARMS),
              "fixed",v["same"]["fixed_score"],v["future"]["fixed_score"],
              "tested",v["same"]["tested"],"better",v["same"]["positive"],v["future"]["positive"],flush=True)
    report={}
    for g in ("dev","holdout"):
        arms={a:[t for t in cases if t["cohort"]==g and t["arm"]==a] for a in ARMS}
        data={}
        for a,arr in arms.items():
            data[a]=dict(cases=len(arr),max_wall=max(x["seconds"] for x in arr),
                         median_wall=median(x["seconds"] for x in arr))
            for k in ("score","base","energy","commands","moves","moved_boxes","raw_best",
                      "fixed_score","fixed_moves","fixed_moved_boxes",
                      "witnessed","alternate","late","blocked","planned","tested","positive",
                      "incumbent_updates","macro_win","rollouts","evals","deadline","op_cap","fallback"):
                data[a][k]=sum(x[k] for x in arr)
        for label,old,k in (("wall_vs_restart","restarts","score"),("wall_vs_same","same","score"),
                            ("fixed_vs_same","same","fixed_score")):
            comp=[b2[k]-b1[k] for b1,b2 in zip(arms[old],arms["future"],strict=True)]
            data[label]=dict(delta=sum(comp),median_delta=median(comp),
                             wtl=[sum(x>0 for x in comp),sum(x==0 for x in comp),sum(x<0 for x in comp)],
                             min_delta=min(comp),max_delta=max(comp),
                             losses=[dict(seed=y["seed"],delta=d,old=x[k],new=y[k])
                                     for x,y,d in zip(arms[old],arms["future"],comp,strict=True) if d<0])
        report[g]=data
    report["bare"]=dict(cases=len(bare),max_wall=max(x["seconds"] for x in bare),
                        max_commands=max(x["commands"] for x in bare))
    (work/"summary.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report,indent=2),flush=True)

if __name__=="__main__":
    main()
