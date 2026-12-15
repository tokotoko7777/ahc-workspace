#!/usr/bin/env python3
"""Paired generation/official viz and an independent inclusive-polygon checker."""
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
TRACE=("coarse","gain","perimeter","start","start_perimeter","tries","valid","accepted","improved",
       "multi_x","multi_y","corners_before","corners_after","start_hash")
ARMS=("legacy","fine","mono","mesh","resource")

def sha(data):
    return hashlib.sha256(data).hexdigest()

def write(path,data):
    with path.open("w",newline="") as f:
        w=csv.DictWriter(f,list(dict.fromkeys(k for r in data for k in r)),lineterminator="\n")
        w.writeheader();w.writerows(data)

def generate(tools,work):
    used=set()
    for f,c in ((Path(__file__).parent/"previous-research-seeds.txt",144),(tools/"seeds.txt",100)):
        z=list(map(int,f.read_text().split()))
        assert len(z)==len(set(z))==c and not used.intersection(z)
        used.update(z)
    rows=[]
    for part,num in PARTS.items():
        for i in range(num):
            label=f"dot-ahc039-topology-preserving-mesh-v1/{part}/{i}"
            seed=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],"big")
            assert seed not in used
            used.add(seed)
            rows.append(dict(seed=seed,cohort=part,index=i,label=label,file=f"{len(rows):04d}.txt"))
    f=work/"generated-seeds.txt";f.write_text("".join(f"{r['seed']}\n" for r in rows))
    subprocess.run([tools/"target/release/gen",f],cwd=work,check=True)
    known={sha(p.read_bytes()) for p in (tools/"in").glob("*.txt")}
    assert len(known)==100
    for r in rows:
        raw=(work/"in"/r["file"]).read_bytes()
        assert int(raw.split(maxsplit=1)[0])==5000
        a=sha(raw);assert a not in known
        known.add(a);r.update(input_sha256=a)
    write(work/"cases.csv",rows)

def check(data,out):
    n,*v=map(int,data.split())
    assert len(v)==4*n
    m,*q=map(int,out.split())
    assert 4<=m<=1000 and len(q)==2*m
    points=list(zip(q[::2],q[1::2],strict=True))
    assert len(set(points))==m and all(0<=x<=100000 and 0<=y<=100000 for x,y in points)
    edge=[]
    perimeter=0
    for (a,b),(c,d) in zip(points,points[1:]+points[:1],strict=True):
        assert (a==c)!=(b==d)
        edge.append((min(a,c),max(a,c),min(b,d),max(b,d)))
        perimeter+=abs(a-c)+abs(b-d)
    assert perimeter<=400000
    for j,(a,b,c,d) in enumerate(edge):
        for i in range(j):
            e,f,g,h=edge[i]
            left,right,down,up=max(a,e),min(b,f),max(c,g),min(d,h)
            if left>right or down>up:continue
            assert (i==j-1 or i==0 and j==m-1) and left==right and up==down
    vert=[(x,l,h) for x,y,l,h in edge if x==y]
    hori=[(l,h,y) for l,h,y,d in edge if y==d]
    caught=[0,0]
    for i,(x,y) in enumerate(zip(v[::2],v[1::2],strict=True)):
        if any(k==y and a<=x<=b for a,b,k in hori):inside=True
        else:
            crosses=0;on=False
            for a,b,c in vert:
                if a==x and b<=y<=c:
                    on=True;break
                if a>x and b<=y<c:crosses+=1
            inside=on or crosses%2==1
        caught[i>=n]+=inside
    gain=caught[0]-caught[1]
    return dict(score=max(0,1+gain),gain=gain,perimeter=perimeter,vertices=m,
                positive=caught[0],negative=caught[1],output_sha256=sha(out))

def trial(tools,work,c,arm):
    case=work/"in"/c["file"]
    dat=case.read_bytes();assert sha(dat)==c["input_sha256"]
    start=perf_counter()
    p=subprocess.run([work/arm],input=dat,capture_output=True,check=True,timeout=2)
    seconds=perf_counter()-start
    assert seconds<2,(c,arm,seconds)
    q=check(dat,p.stdout)
    if arm=="legacy":
        r=re.fullmatch(rb"base=(\d+) gain=(\d+) perimeter=(\d+)\s*",p.stderr)
        assert r and (q["gain"],q["perimeter"])==tuple(map(int,r.groups()[1:]))
    elif arm=="bare":assert not p.stderr
    else:
        r=re.fullmatch(rb"Study = "+rb" ".join([rb"(-?\d+)"]*len(TRACE))+rb"\s*",p.stderr)
        assert r,(c,arm,p.stderr)
        z=dict(zip(TRACE,map(int,r.groups()),strict=True))
        assert (z["gain"],z["perimeter"])==(q["gain"],q["perimeter"])
        assert z["gain"]>=z["start"]
        q.update(z)
    f=work/(c["file"]+"."+arm+".out");f.write_bytes(p.stdout)
    a=subprocess.run([tools/"target/release/vis",case,f],cwd=work,
                     capture_output=True,check=True,timeout=18)
    assert f"Score = {q['score']}".encode() in (a.stdout.strip(),a.stderr.strip()),(c,arm,a)
    q.update(seconds=round(seconds,6),arm=arm,seed=c["seed"],cohort=c["cohort"],input_sha256=c["input_sha256"])
    return q

def compare(a,b):
    p=list(zip(a,b,strict=True))
    assert all(x["seed"]==y["seed"] and x["input_sha256"]==y["input_sha256"] for x,y in p)
    d=[y["score"]-x["score"] for x,y in p]
    return dict(delta=sum(d),relative=sum(d)/sum(x["score"] for x,y in p),median=median(d),
        wtl=[sum(z>0 for z in d),d.count(0),sum(z<0 for z in d)],best=max(d),worst=min(d),
        losses=[dict(seed=x["seed"],score_from=x["score"],score_to=y["score"]) for (x,y),z in zip(p,d) if z<0])

def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path);p.add_argument("work",type=Path)
    p.add_argument("cohort",choices=["generate",*PARTS])
    a=p.parse_args()
    tools,work=a.tools.resolve(),a.work.resolve()
    if a.cohort=="generate":generate(tools,work);return
    with (work/"cases.csv").open() as f: cases=[r for r in csv.DictReader(f) if r["cohort"]==a.cohort]
    arms=ARMS if a.cohort!="bare" else ("legacy","mono","bare")
    results=[]
    for i,c in enumerate(cases):
        q={}
        for j in range(len(arms)):
            k=arms[(i+j)%len(arms)]
            q[k]=trial(tools,work,c,k)
        if "fine" in q:
            assert len({(q[k]["start"],q[k]["start_perimeter"],q[k]["start_hash"]) for k in ("fine","mono","mesh","resource")})==1
            assert min(q["mono"]["multi_x"],q["mono"]["multi_y"])==0
            assert all(q[k]["coarse"]==q["legacy"]["gain"] for k in ("fine","mono","mesh","resource"))
        results.extend(q[k] for k in arms)
        write(work/(a.cohort+".csv"),results)
        print(c["seed"]," ".join(f"{k}={q[k]['score']}/{q[k]['vertices']}/{q[k]['seconds']:.3f}" for k in arms),flush=True)
    by=lambda k:[r for r in results if r["arm"]==k]
    summary={}
    for k in arms:
        z=by(k)
        summary[k]=dict(score=sum(r["score"] for r in z),n=len(z),perimeter=sum(r["perimeter"] for r in z),
            max_p=max(r["perimeter"] for r in z),max_vertices=max(r["vertices"] for r in z),
            median_seconds=median(r["seconds"] for r in z),max_seconds=max(r["seconds"] for r in z),
            tries=sum(r.get("tries",0) for r in z),valid=sum(r.get("valid",0) for r in z),
            accepted=sum(r.get("accepted",0) for r in z),
            neither_monotone=sum(min(r.get("multi_x",0),r.get("multi_y",0))>0 for r in z))
    for x,y in (("legacy","fine"),("fine","mono"),("mono","mesh"),("resource","mesh"),
                ("legacy","mesh"),("legacy","bare"),("mono","bare")):
        if x in arms and y in arms:summary[y+"_vs_"+x]=compare(by(x),by(y))
    (work/(a.cohort+"-summary.json")).write_text(json.dumps(summary,indent=2)+"\n")
    print(json.dumps(summary,indent=2))
if __name__=="__main__":main()
