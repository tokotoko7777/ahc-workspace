#!/usr/bin/env python3
"""Run the same inputs serially and cross-check both rule engines."""
import argparse
from collections import Counter
import csv
import hashlib
import json
from pathlib import Path
from statistics import mean, median
import subprocess
from time import perf_counter
import re
from replay import score as replay

COHORTS={"dev":8,"holdout":24,"bare":4}
TAGS=("base","model","small","bombs","maxparallel","parallelturns","early",
      "plans","valid","assign","checks","rejected","stalls","updates")

def sha(data):
    return hashlib.sha256(data).hexdigest()

def write(path,rows):
    with path.open("w",newline="") as f:
        w=csv.DictWriter(f,list(dict.fromkeys(k for r in rows for k in r)),lineterminator="\n")
        w.writeheader();w.writerows(rows)

def generate(tools,work):
    o=set(map(int,Path(__file__).with_name("older-seeds.txt").read_text().split()))
    s=set(map(int,(tools.parent/"system_seeds.txt").read_text().split()))
    assert len(o)==84 and len(s)==2000 and o.isdisjoint(s)
    known=o|s;rows=[]
    for g,n in COHORTS.items():
        for i in range(n):
            m=f"dot-ahc033-temporal-yard-b1/{g}/{i}"
            k=int.from_bytes(hashlib.sha256(m.encode()).digest()[:8],"big")
            assert k not in known;known.add(k)
            rows.append(dict(cohort=g,index=i,seed=k,label=m,file=f"{len(rows):04d}.txt"))
    z=work/"seeds.txt";z.write_text("".join(f"{r['seed']}\n" for r in rows))
    subprocess.run([tools/"target/release/gen",z],cwd=work,check=True)
    h={sha(p.read_bytes()) for p in (tools/"in").glob("*.txt")}
    assert h and len(h)==len(list((tools/"in").glob("*.txt")))
    for r in rows:
        x=sha((work/"in"/r["file"]).read_bytes())
        assert x not in h;h.add(x);r["input_sha256"]=x
    write(work/"cases.csv",rows);return rows

def one(tools,work,case,arm):
    src=work/"in"/case["file"]
    data=src.read_bytes();start=perf_counter()
    res=subprocess.run([work/arm],input=data,capture_output=True,check=True,timeout=3)
    secs=perf_counter()-start
    assert secs<3
    a=replay(data,res.stdout)
    assert a["inversions"]==a["wrong"]==a["missing"]==0,(case,arm,a)
    output=work/(case["file"]+"."+arm+".out");output.write_bytes(res.stdout)
    tool=subprocess.run([tools/"target/release/vis",src,output],cwd=work,capture_output=True,check=True,timeout=10)
    m=re.search(rb"Score = (\d+)",tool.stdout+tool.stderr)
    assert m and int(m[1])==a["score"],(case,arm,a,tool.stdout,tool.stderr)
    lines=res.stdout.decode().splitlines()
    a.update(cohort=case["cohort"],seed=case["seed"],arm=arm,seconds=round(secs,6),
             sha256=sha(res.stdout),presses=sum(x.count("P") for x in lines),
             small_picks=sum(x.count("P") for x in lines[1:]),blast_count=sum(x.count("B") for x in lines),
             multi_moves=sum(sum(t<len(x) and x[t] in "UDLRPQ" for x in lines)>1 for t in range(a["turns"])))
    if arm=="prior":
        assert res.stderr.strip()==f"Model = {a['score']}".encode()
    elif arm=="bare":
        assert not res.stderr
    else:
        m=re.fullmatch(rb"TEMP "+rb" ".join([rb"(\d+)"]*len(TAGS))+rb"\s*",res.stderr)
        assert m,(case,arm,res.stderr)
        a.update(zip(TAGS,map(int,m.groups()),strict=True))
        assert a["score"]==a["model"]<=a["base"]
        if arm in ("coarse","coarse_once"):assert a["early"]==0
        if arm in ("coarse","event","mixed","serial"):assert secs>1.17
    return a

def pair(x,y):
    pairs=list(zip(x,y,strict=True))
    assert all(a["seed"]==b["seed"] for a,b in pairs)
    ds=[b["score"]-a["score"] for a,b in pairs]
    rr=[b["score"]/a["score"] for a,b in pairs]
    return dict(delta=sum(ds),relative=sum(ds)/sum(a["score"] for a,b in pairs),
                wtl=[sum(d<0 for d in ds),ds.count(0),sum(d>0 for d in ds)],median_delta=median(ds),
                mean_ratio=mean(rr),median_ratio=median(rr),worst=max(ds),best=min(ds),
                losses=[dict(seed=b["seed"],base=a["score"],candidate=b["score"],delta=d,
                       base_early=a.get("early",0),candidate_early=b.get("early",0),
                       base_blast=a["blast_count"],candidate_blast=b["blast_count"])
                       for (a,b),d in zip(pairs,ds) if d>0])

def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path);p.add_argument("work",type=Path)
    p.add_argument("cohort",choices=["generate",*COHORTS])
    p.add_argument("--arms",default="")
    a=p.parse_args();tool,work=a.tools.resolve(),a.work.resolve()
    if a.cohort=="generate":generate(tool,work);return
    f=work/"cases.csv"
    cases=list(csv.DictReader(f.open())) if f.exists() else generate(tool,work)
    arms=a.arms.split(",") if a.arms else (
        ["prior","copy","serial","coarse_once","event_once","coarse","event","mixed"] if a.cohort=="dev"
        else ["prior","serial","coarse","event","mixed"] if a.cohort=="holdout" else ["bare"])
    rows=[]
    for i,c in enumerate(r for r in cases if r["cohort"]==a.cohort):
        got={}
        for j in range(len(arms)):
            k=arms[(i+j)%len(arms)];got[k]=one(tool,work,c,k)
        if "copy" in got:assert got["copy"]["sha256"]==got["prior"]["sha256"]
        if "prior" in got:
            for k in arms:
                if k!="prior":assert got[k]["base"]==got["prior"]["score"]
        rows.extend(got[k] for k in arms);write(work/(a.cohort+".csv"),rows)
        print(c["seed"]," ".join(f"{k}={got[k]['score']}/{got[k]['seconds']:.3f}" for k in arms),flush=True)
    by=lambda k:[r for r in rows if r["arm"]==k]
    stats={}
    for k in arms:
        r=by(k)
        stats[k]=dict(n=len(r),max_time=max(t["seconds"] for t in r),median_time=median(t["seconds"] for t in r),
                      min_score=min(t["score"] for t in r),max_score=max(t["score"] for t in r),
                      early_distribution=dict(Counter(t.get("early",0) for t in r)))
        for f in ("score","turns","inversions","wrong","missing","presses","small_picks","blast_count","multi_moves",
                  "early","plans","valid","assign","checks","rejected","stalls","updates","parallelturns"):
            stats[k][f]=sum(t.get(f,0) for t in r)
    for x,y in (("prior","serial"),("prior","coarse"),("prior","event"),("prior","mixed"),
                ("serial","coarse"),("serial","event"),("serial","mixed"),
                ("coarse_once","event_once"),("coarse","event"),("coarse","mixed"),("event","mixed")):
        if x in arms and y in arms:stats[y+"_vs_"+x]=pair(by(x),by(y))
    (work/(a.cohort+"-summary.json")).write_text(json.dumps(stats,indent=2)+"\n")
    print(json.dumps({a:{k:v for k,v in b.items() if k!="losses"} for a,b in stats.items()},indent=2))
if __name__=="__main__":main()
