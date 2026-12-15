#!/usr/bin/env python3
"""Pair the official AHC037 generator and vis with a separate exact replay."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
from statistics import median
import subprocess
from time import perf_counter

PARTS={"dev":8,"holdout":24,"bare":4}
ARMS=("heap","same","fixed","control","joint")
TRACE=("model_cost","initial","fixed_after","starts","patches","accepted","cumulative_savings","chosen")

def digest(raw):return hashlib.sha256(raw).hexdigest()

def write(path,rows):
    with path.open("w",newline="") as f:
        w=csv.DictWriter(f,list(dict.fromkeys(k for r in rows for k in r)),lineterminator="\n")
        w.writeheader();w.writerows(rows)

def generate(tools,work):
    prior=Path(__file__).parent/"previous-research-seeds.txt"
    used=set()
    for f,c in ((prior,112),(tools/"seeds.txt",100)):
        seq=list(map(int,f.read_text().split()))
        assert len(seq)==len(set(seq))==c and not used.intersection(seq)
        used.update(seq)
    rows=[]
    for cohort,n in PARTS.items():
        for i in range(n):
            label=f"dot-ahc037-subset-reassociation-v1/{cohort}/{i}"
            seed=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],"big")
            assert seed not in used
            used.add(seed)
            rows.append(dict(seed=seed,cohort=cohort,index=i,label=label,file=f"{len(rows):04d}.txt"))
    f=work/"generated-seeds.txt";f.write_text("".join(f"{r['seed']}\n" for r in rows))
    subprocess.run([tools/"target/release/gen",f],cwd=work,check=True)
    hashes={digest(f.read_bytes()) for f in (tools/"in").glob("*.txt")}
    assert len(hashes)==100
    for r in rows:
        data=(work/"in"/r["file"]).read_bytes()
        z=digest(data)
        assert z not in hashes
        hashes.add(z)
        r.update(input_sha256=z)
    write(work/"cases.csv",rows)

def replay(data,out):
    v=list(map(int,data.split()))
    n=v[0];points=set(zip(v[1::2],v[2::2],strict=True))
    assert n==len(points) and n==1000
    lines=out.splitlines()
    count,=map(int,lines[0].split())
    assert 0<=count<=5*n and count==len(lines)-1
    made={(0,0)}
    cost=0
    for line in lines[1:]:
        x,y,z,w=map(int,line.split())
        assert 0<=x<=z<10**9 and 0<=y<=w<10**9 and (x,y) in made
        made.add((z,w))
        cost+=z-x+w-y
    assert points<=made
    L=max(v[1:])
    score=(2*10**6*n*L+1+cost)//(2*(1+cost))
    return dict(score=score,cost=cost,operations=count,junctions=len(made-points-{(0,0)}),
                output_sha256=digest(out))

def measured(tools,work,c,arm):
    case=work/"in"/c["file"]
    raw=case.read_bytes();assert digest(raw)==c["input_sha256"]
    start=perf_counter()
    run=subprocess.run([work/arm],input=raw,capture_output=True,check=True,timeout=2)
    seconds=perf_counter()-start
    assert seconds<2,(arm,c,seconds)
    values=replay(raw,run.stdout)
    if arm=="bare":assert not run.stderr
    else:
        m=re.fullmatch(rb"Study = "+rb" ".join([rb"(-?\d+)"]*len(TRACE))+rb"\s*",run.stderr)
        assert m is not None,(arm,run.stderr)
        values.update(zip(TRACE,map(int,m.groups()),strict=True))
        assert values["model_cost"]==values["cost"]
    output=work/(c["file"]+"."+arm+".out")
    output.write_bytes(run.stdout)
    score=subprocess.run([tools/"target/release/vis",case,output],cwd=work,capture_output=True,check=True,timeout=20)
    assert score.stdout.strip()==f'Score = {values["score"]}'.encode(),(c,arm,score.stdout)
    values.update(arm=arm,seconds=round(seconds,6),cohort=c["cohort"],seed=c["seed"],input_sha256=c["input_sha256"])
    return values

def compare(a,b):
    pairs=list(zip(a,b,strict=True))
    assert all(x["seed"]==y["seed"] and x["input_sha256"]==y["input_sha256"] for x,y in pairs)
    s=[y["score"]-x["score"] for x,y in pairs]
    cost=[y["cost"]-x["cost"] for x,y in pairs]
    return dict(score_delta=sum(s),score_ratio_delta=sum(s)/sum(x["score"] for x,_ in pairs),
                cost_delta=sum(cost),cost_ratio_delta=sum(cost)/sum(x["cost"] for x,_ in pairs),
                score_wtl=[sum(d>0 for d in s),s.count(0),sum(d<0 for d in s)],
                median_score_change=median(s),minimum_score_change=min(s),maximum_score_change=max(s),
                losses=[dict(seed=x["seed"],score_from=x["score"],score_to=y["score"]) for x,y in pairs if y["score"]<x["score"]])

def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path);p.add_argument("work",type=Path)
    p.add_argument("cohort",choices=["generate",*PARTS])
    a=p.parse_args()
    tools,work=a.tools.resolve(),a.work.resolve()
    if a.cohort=="generate":generate(tools,work);return
    with (work/"cases.csv").open() as f:cases=[r for r in csv.DictReader(f) if r["cohort"]==a.cohort]
    arms=ARMS if a.cohort!="bare" else ("same","control","joint","bare")
    rows=[]
    for i,c in enumerate(cases):
        values={}
        for j in range(len(arms)):
            arm=arms[(i+j)%len(arms)]
            values[arm]=measured(tools,work,c,arm)
        if "heap" in values:
            assert values["heap"]["output_sha256"]==values["same"]["output_sha256"]
            assert values["fixed"]["initial"]==values["same"]["cost"]
            assert values["fixed"]["cost"]<=values["same"]["cost"]
        for k in ("control","joint"):
            assert values[k]["cost"]<=values["same"]["cost"] and values[k]["starts"]>=1
        rows.extend(values[k] for k in arms)
        write(work/(a.cohort+".csv"),rows)
        print(c["seed"]," ".join(f"{k}={values[k]['score']}/{values[k].get('starts',0)}/{values[k]['seconds']:.4f}" for k in arms),flush=True)
    summary={}
    by=lambda k:[r for r in rows if r["arm"]==k]
    for k in arms:
        q=by(k)
        summary[k]=dict(n=len(q),score=sum(z["score"] for z in q),cost=sum(z["cost"] for z in q),
            ops=sum(z["operations"] for z in q),max_ops=max(z["operations"] for z in q),
            max_seconds=max(z["seconds"] for z in q),median_seconds=median(z["seconds"] for z in q),
            starts=sum(z.get("starts",0) for z in q),patches=sum(z.get("patches",0) for z in q),
            accepted=sum(z.get("accepted",0) for z in q))
    for x,y in (("heap","same"),("same","fixed"),("same","control"),("same","joint"),("control","joint"),("same","bare"),("control","bare")):
        if x in arms and y in arms:summary[y+"_vs_"+x]=compare(by(x),by(y))
    (work/(a.cohort+"-summary.json")).write_text(json.dumps(summary,indent=2)+"\n")
    print(json.dumps(summary,indent=2))
if __name__=="__main__":main()
