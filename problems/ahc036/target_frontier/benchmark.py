#!/usr/bin/env python3
"""Official gen/vis with independent A/B and itinerary replay; paired CPU budget."""
from pathlib import Path
import argparse
import csv
import hashlib
import json
import subprocess
import time
import re
from statistics import median

PARTS={"dev":8,"holdout":24,"bare":4}
ARMS=("prior","greedy","fixed","control","joint")
STATS=("layouts","chosen","old_full","first_full","multi","peak","scanned","witnesses","components","base_signals")

def sha(data):
    return hashlib.sha256(data).hexdigest()

def sheet(path,rows):
    with path.open("w",newline="") as f:
        w=csv.DictWriter(f,list(dict.fromkeys(k for r in rows for k in r)),lineterminator="\n")
        w.writeheader()
        w.writerows(rows)

def generate(tools,work,system_seed_file):
    families=[(Path(__file__).parent/"previous-research-seeds.txt",72),
              (tools/"seeds.txt",100),(system_seed_file,2000)]
    used=set()
    for f,num in families:
        seq=list(map(int,f.read_text().split()))
        assert len(seq)==len(set(seq))==num and not used.intersection(seq)
        used.update(seq)
    records=[]
    for cohort,n in PARTS.items():
        for k in range(n):
            label=f"dot-ahc036-all-optimal-arrivals-v1/{cohort}/{k}"
            seed=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],"big")
            assert seed not in used
            used.add(seed)
            records.append(dict(seed=seed,cohort=cohort,index=k,label=label,
                                file=f"{len(records):04d}.txt"))
    seed_file=work/"generated-seeds.txt"
    seed_file.write_text("".join(f"{r['seed']}\n" for r in records))
    subprocess.run([tools/"target/release/gen",seed_file],cwd=work,check=True)
    hashes={sha(f.read_bytes()) for f in (tools/"in").glob("*.txt")}
    assert len(hashes)==100
    for row in records:
        raw=(work/"in"/row["file"]).read_bytes()
        n,m,t,la,lb=map(int,raw.splitlines()[0].split())
        assert n==t==600 and 4<=lb<=24
        h=sha(raw)
        assert h not in hashes
        hashes.add(h)
        row.update(input_sha256=h,m=m,la=la,lb=lb)
    sheet(work/"cases.csv",records)

def replay(case,raw):
    numbers=list(map(int,case.split()))
    n,m,t,la,lb=numbers[:5]
    assert len(numbers)==5+2*m+t+2*n
    edges={tuple(numbers[i:i+2]) for i in range(5,5+2*m,2)}
    itinerary=numbers[5+2*m:5+2*m+t]
    lines=raw.splitlines()
    assert 0<=len(lines)-1<=100000
    a=tuple(map(int,lines[0].split()))
    assert len(a)==la and min(a)>=0 and max(a)<n
    b=[-1]*lb
    p=0
    at=int(t>0 and itinerary[0]==0)
    signals=moves=full=0
    for op in lines[1:]:
        col=op.split()
        if col[0]==b"s":
            k,i,j=map(int,col[1:])
            assert 1<=k<=lb and 0<=i<=la-k and 0<=j<=lb-k
            b[j:j+k]=a[i:i+k]
            signals+=1
            full+=k==lb
        else:
            assert col[0]==b"m"
            q,=map(int,col[1:])
            assert tuple(sorted((p,q))) in edges and q in b
            p=q;moves+=1
            if at<t and q==itinerary[at]:at+=1
    assert at==t
    return dict(score=signals,moves=moves,full=full,actions=moves+signals,
                layout_sha256=sha(b" ".join(lines[0].split())),output_sha256=sha(raw))

def check(tools,work,case,arm):
    c=work/"in"/case["file"]
    data=c.read_bytes()
    assert sha(data)==case["input_sha256"]
    start=time.perf_counter()
    a=subprocess.run([work/arm],input=data,capture_output=True,check=True,timeout=3)
    secs=time.perf_counter()-start
    assert secs<3
    values=replay(data,a.stdout)
    out=work/(case["file"]+"."+arm+".out")
    out.write_bytes(a.stdout)
    s=subprocess.run([tools/"target/release/vis",c,out],cwd=work,
                     capture_output=True,check=True,timeout=25)
    assert re.fullmatch(rb"Score = (\d+)\s*",s.stderr) is not None,s.stderr
    assert s.stderr.strip()==f"Score = {values['score']}".encode()
    if arm=="bare":assert not a.stderr
    else:
        diag=re.fullmatch(rb"Model = (\d+)\s*",a.stderr) if arm=="prior" else re.fullmatch(
            rb"Model = (\d+)\s*Trial = "+rb" ".join([rb"(-?\d+)"]*len(STATS))+rb"\s*",a.stderr)
        assert diag is not None,a.stderr
        assert int(diag[1])==values["score"]
        if arm!="prior":values.update(zip(STATS,map(int,diag.groups()[1:]),strict=True))
    values.update(seconds=round(secs,6),arm=arm,seed=case["seed"],input_sha256=case["input_sha256"],
                  cohort=case["cohort"],m=int(case["m"]),la=int(case["la"]),lb=int(case["lb"]))
    if arm in ("control","joint"):
        assert values["score"]<=values["base_signals"]<=values["old_full"]
    return values

def cmp(a,b):
    assert all(x["seed"]==y["seed"] and x["input_sha256"]==y["input_sha256"] for x,y in zip(a,b,strict=True))
    vals=[y["score"]-x["score"] for x,y in zip(a,b,strict=True)]
    return dict(delta=sum(vals),relative=sum(vals)/sum(x["score"] for x in a),
                median_delta=median(vals),wtl=[sum(z<0 for z in vals),vals.count(0),sum(z>0 for z in vals)],
                best=min(vals),worst=max(vals),losses=[{"seed":y["seed"],"lb":y["lb"],
                "from":x["score"],"to":y["score"]} for x,y in zip(a,b,strict=True) if y["score"]>x["score"]])

def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path)
    p.add_argument("work",type=Path)
    p.add_argument("cohort",choices=["generate",*PARTS])
    p.add_argument("--system-seeds",type=Path)
    a=p.parse_args()
    tools,work=a.tools.resolve(),a.work.resolve()
    if a.cohort=="generate":generate(tools,work,a.system_seeds);return
    with (work/"cases.csv").open() as f:cases=[r for r in csv.DictReader(f) if r["cohort"]==a.cohort]
    arms=ARMS if a.cohort!="bare" else ("prior","control","joint","bare")
    ledger=[]
    for i,c in enumerate(cases):
        q={}
        for j in range(len(arms)):
            v=arms[(i+j)%len(arms)]
            q[v]=check(tools,work,c,v)
        if "fixed" in q:
            x,y=q["greedy"],q["fixed"]
            assert x["layout_sha256"]==y["layout_sha256"] and y["first_full"]<1_000_000
            assert x["full"]==x["score"] and y["full"]==y["score"] and y["score"]<=x["score"]
        assert q["control"]["score"]<=q["prior"]["score"] and q["joint"]["score"]<=q["prior"]["score"]
        ledger.extend(q[k] for k in arms)
        sheet(work/(a.cohort+".csv"),ledger)
        print(c["seed"],"LB="+c["lb"]," ".join(f"{k}={q[k]['score']}/{q[k].get('layouts',0)}/{q[k]['seconds']:.3f}" for k in arms),flush=True)
    summary={}
    by=lambda k:[r for r in ledger if r["arm"]==k]
    for k in arms:
        l=by(k)
        summary[k]=dict(n=len(l),score=sum(x["score"] for x in l),moves=sum(x["moves"] for x in l),
            full=sum(x["full"] for x in l),max_actions=max(x["actions"] for x in l),
            median_seconds=median(x["seconds"] for x in l),max_seconds=max(x["seconds"] for x in l),
            layouts=sum(x.get("layouts",0) for x in l),multi=sum(x.get("multi",0) for x in l),
            max_frontier=max(x.get("peak",0) for x in l),scanned=sum(x.get("scanned",0) for x in l))
    for x,y in (("greedy","fixed"),("prior","control"),("prior","joint"),("control","joint"),("prior","bare")):
        if x in arms and y in arms:summary[y+"_vs_"+x]=cmp(by(x),by(y))
    (work/(a.cohort+"-summary.json")).write_text(json.dumps(summary,indent=2)+"\n")
    print(json.dumps(summary,indent=2))
if __name__=="__main__":main()
