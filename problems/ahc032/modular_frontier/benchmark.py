#!/usr/bin/env python3
"""Independent final modular replay, paired with the original Rust scorer."""
import argparse
import csv
import hashlib
import json
import re
import subprocess
from pathlib import Path
from statistics import mean, median
from time import perf_counter

MOD=998244353
COHORTS={"dev":8,"holdout":24,"bare":4}
LOG=("base","model","picked_width","warm_depth","warm_legal","warm_examined","warm_kept",
     "extra_depth","extra_legal","extra_examined","extra_kept","extra_full","extra_runs",
     "extra_width","interior_model","edge_model","corner_model","warm_full","warm_grid","extra_grid","extra_trunc")

def sha(s):
    return hashlib.sha256(s).hexdigest()

def seed(label,endian):
    return int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],endian)

def write(path,rows):
    with path.open("w",newline="") as f:
        w=csv.DictWriter(f,list(dict.fromkeys(k for r in rows for k in r)),lineterminator="\n")
        w.writeheader();w.writerows(rows)

def create(tool,work):
    old={seed(f"ahc032/{v}/{c}/{i}","little") for v in ("orientation-portfolio-v1","coupled-stamp-v1") for c in ("dev","holdout") for i in range(16)}
    assert len(old)==64
    sample=set(map(int,(tool/"seeds.txt").read_text().split()))
    assert sample.isdisjoint(old) and len(sample)==100
    known=old|sample
    rows=[]
    for c,n in COHORTS.items():
        for i in range(n):
            label=f"dot-ahc032-modular-frontier-b1/{c}/{i}"
            s=seed(label,"big")
            assert s not in known
            known.add(s)
            rows.append(dict(cohort=c,index=i,seed=s,label=label,file=f"{len(rows):04d}.txt"))
    k=work/"seeds.txt"
    k.write_text("".join(f"{r['seed']}\n" for r in rows))
    subprocess.run([tool/"target/release/gen",k],cwd=work,check=True)
    hashes={sha(p.read_bytes()) for p in (tool/"in").glob("*.txt")}
    assert len(hashes)==100
    for r in rows:
        h=sha((work/"in"/r["file"]).read_bytes())
        assert h not in hashes
        hashes.add(h);r["input_sha256"]=h
    write(work/"cases.csv",rows)
    return rows

def replay(data,out):
    n,m,k,*v=map(int,data.split())
    assert (n,m,k)==(9,20,81) and len(v)==n*n+9*m
    count,*ops=map(int,out.split())
    assert 0<=count<=k and len(ops)==3*count
    b=v[:81];c=[0,0,0]
    for a,y,x in zip(ops[::3],ops[1::3],ops[2::3],strict=True):
        assert 0<=a<m and 0<=y<=6 and 0<=x<=6
        c[(y==6)+(x==6)]+=1
        for j in range(3):
            for i in range(3):
                b[(y+j)*9+x+i]+=v[81+9*a+3*j+i]
    b=[z%MOD for z in b]
    buckets=[[b[j*9+i] for j in range(9) for i in range(9) if (j>=6)+(i>=6)==s] for s in range(3)]
    assert [len(s) for s in buckets]==[36,36,9]
    return dict(score=sum(b),presses=count,interior=c[0],edge=c[1],corner=c[2],
                small_points=sum(buckets[0]),edge_points=sum(buckets[1]),corner_points=sum(buckets[2]),
                deficiency=max(b)-min(b),tail=sum(z<MOD*0.90 for z in b))

def one(tool,work,r,arm):
    src=work/"in"/r["file"]
    data=src.read_bytes();start=perf_counter()
    p=subprocess.run([work/arm],input=data,capture_output=True,check=True,timeout=2.2)
    secs=perf_counter()-start
    assert secs<2,(arm,r,secs)
    a=replay(data,p.stdout)
    out=work/(r["file"]+"."+arm+".out");out.write_bytes(p.stdout)
    vis=subprocess.run([tool/"target/release/vis",src,out],cwd=work,capture_output=True,check=True,timeout=10)
    assert vis.stdout.strip()==f"Score = {a['score']}".encode(),vis.stdout
    a.update(cohort=r["cohort"],seed=r["seed"],arm=arm,seconds=round(secs,6),sha256=sha(p.stdout))
    if arm in ("prior","prior0"):
        m=re.fullmatch(rb"initial=(\d+) final=(\d+) depth=(\d+) accepted=(\d+) second=(\d+) orientation=(\d+) work=(\d+)\s*",p.stderr)
        assert m,p.stderr
        i,f,d,acc,_,_,w=map(int,m.groups())
        assert i==f==a["score"] and acc==0
        a.update(prior_depth=d,prior_work=w)
    elif arm=="chokudai":
        m=re.fullmatch(rb"iterations=(\d+) evaluations=(\d+)\s*",p.stderr)
        assert m,p.stderr
        a.update(choku_iterations=int(m[1]),choku_evaluations=int(m[2]))
    elif arm=="bare":
        assert not p.stderr,p.stderr
    else:
        m=re.fullmatch(rb"FRONTIER "+rb" ".join([rb"(\d+)"]*len(LOG))+rb"\s*",p.stderr)
        assert m,(r,arm,p.stderr)
        a.update(zip(LOG,map(int,m.groups()),strict=True))
        assert a["base"]<=a["model"]==a["score"]
        assert all(a[k]==a[k+"_model"] for k in ("interior","edge","corner"))
    return a

def diff(left,right):
    pairs=list(zip(left,right,strict=True))
    assert all(a["seed"]==b["seed"] for a,b in pairs)
    ds=[b["score"]-a["score"] for a,b in pairs]
    return dict(delta=sum(ds),relative=sum(ds)/sum(a["score"] for a,b in pairs),
                median_delta=median(ds),wtl=[sum(d>0 for d in ds),sum(d==0 for d in ds),sum(d<0 for d in ds)],
                low=min(ds),high=max(ds), losses=[dict(seed=b["seed"],diff=d,base=a["score"],candidate=b["score"],
                    interior_delta=b["interior"]-a["interior"],edge_delta=b["edge"]-a["edge"],corner_delta=b["corner"]-a["corner"])
                    for (a,b),d in zip(pairs,ds) if d<0])

def main():
    p=argparse.ArgumentParser()
    p.add_argument("official_tools",type=Path);p.add_argument("run",type=Path)
    p.add_argument("cohort",choices=[*COHORTS,"generate"])
    p.add_argument("--arms",default="")
    a=p.parse_args();tool,work=a.official_tools.resolve(),a.run.resolve()
    cs=work/"cases.csv"
    if a.cohort=="generate" or not cs.exists():
        all_cases=create(tool,work)
        if a.cohort=="generate":return
    else:all_cases=list(csv.DictReader(cs.open()))
    arms=a.arms.split(",") if a.arms else (
        ["prior0","prior","chokudai","sorted3500","fixed3500","forecast3500","control","candidate"] if a.cohort=="dev"
        else ["prior","chokudai","fixed3500","forecast3500","control","candidate"] if a.cohort=="holdout" else ["bare"])
    cases=[r for r in all_cases if r["cohort"]==a.cohort]
    results=[]
    for i,r in enumerate(cases):
        q={}
        for j in range(len(arms)):
            n=arms[(i+j)%len(arms)];q[n]=one(tool,work,r,n)
        if "control" in q and "candidate" in q:
            assert q["control"]["base"]==q["candidate"]["base"] and q["control"]["warm_full"]==q["candidate"]["warm_full"]==1,q
        if "prior" in q and q["prior"]["prior_depth"]==49 and "fixed3500" in q and q["fixed3500"]["warm_full"]==1:
            assert q["prior"]["sha256"]==q["fixed3500"]["sha256"],q
        if "sorted3500" in q and q["sorted3500"]["warm_full"]==q["fixed3500"]["warm_full"]==1:
            assert q["sorted3500"]["sha256"]==q["fixed3500"]["sha256"],q
            assert q["sorted3500"]["warm_legal"]==q["fixed3500"]["warm_legal"],q
        results.extend(q[k] for k in arms)
        write(work/(a.cohort+".csv"),results)
        print(r["seed"]," ".join(f"{k}={q[k]['score']}/{q[k]['seconds']:.4f}" for k in arms),flush=True)
    z={}
    def rr(k):return [r for r in results if r["arm"]==k]
    for k in arms:
        t=rr(k)
        z[k]=dict(n=len(t),score=sum(r["score"] for r in t),max_time=max(r["seconds"] for r in t),
                  median_time=median(r["seconds"] for r in t),mean_time=mean(r["seconds"] for r in t))
        for f in ("presses","interior","edge","corner","small_points","edge_points","corner_points","tail",
                  "prior_work","warm_legal","warm_examined","warm_kept","extra_legal","extra_examined","extra_kept","extra_full","extra_runs"):
            z[k][f]=sum(r.get(f,0) for r in t)
        z[k]["extension_picked"]=sum(r.get("picked_width",0)>0 for r in t)
    for x,y in (("prior0","prior"),("prior","fixed3500"),("fixed3500","forecast3500"),("chokudai","control"),
                ("chokudai","candidate"),("fixed3500","control"),("fixed3500","candidate"),("control","candidate")):
        if x in arms and y in arms:z[y+"_vs_"+x]=diff(rr(x),rr(y))
    (work/(a.cohort+"-summary.json")).write_text(json.dumps(z,indent=2)+"\n")
    print(json.dumps({a:{k:v for k,v in b.items() if k!="losses"} for a,b in z.items()},indent=2))
if __name__=="__main__":main()
