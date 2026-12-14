#!/usr/bin/env python3
"""Matched 1700 ms schedules with an independent explicit action replay."""
from pathlib import Path
from collections import deque
from hashlib import sha256
from statistics import median
from time import perf_counter
import argparse
import csv
import json
import re
import subprocess

SETS = {"dev":8, "holdout":20, "bare":4}
ARMS = ("archive","single","gate")
FIELDS = ("initial","shared","raw","fallback","refits","refits_improved",
          "gate_attempts","gate_evaluated","gate_usable","gate_accepted","gate_net","opened_tasks")

def digest(b):
    return sha256(b).hexdigest()

def save_csv(path,rows):
    with path.open("w",newline="") as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator="\n")
        w.writeheader(); w.writerows(rows)

def make_cases(tools,work,tag="c1",prior=()):
    source=tools.parent/"system-seeds.txt"
    assert digest(source.read_bytes())=="0c2ffe8037c0c232ed9775b89a892fc1f68709a1582c83fd6bb609244cefcf32"
    reserved=set(map(int,source.read_text().split()))
    assert len(reserved)==2000
    exclusion_files=sorted((Path(__file__).resolve().parent/"exclusions").glob("*seeds.txt"))
    assert len(exclusion_files)==6
    for p in exclusion_files:
        reserved.update(map(int,p.read_text().split()))
    reserved.update(prior)
    cases=[]
    for group,num in SETS.items():
        for i in range(num):
            label=f"dot-ahc023-ancestor-calendar-{tag}/{group}/{i}"
            seed=(int.from_bytes(sha256(label.encode()).digest()[:8],"big")&~3)|(i%4)
            assert seed not in reserved
            reserved.add(seed)
            cases.append(dict(cohort=group,index=i,label=label,seed=seed,d=1+seed%4,
                              file=f"{len(cases):04d}.txt"))
    (work/"seeds.txt").write_text("\n".join(str(r["seed"]) for r in cases)+"\n")
    subprocess.run([tools/"target/release/gen",work/"seeds.txt"],cwd=work,check=True)
    seen={digest(p.read_bytes()) for p in (tools/"in").glob("*.txt")}
    assert seen
    for r in cases:
        data=(work/"in"/r["file"]).read_bytes()
        key=digest(data)
        assert key not in seen
        seen.add(key)
        r["input_sha256"]=key
    save_csv(work/"cases.csv",cases)
    return cases

def parse(case):
    lines=case.split()
    t,h,w,i0=map(int,lines[:4])
    adj=[[] for _ in range(h*w)]
    at=4
    def link(a,b):
        adj[a].append(b); adj[b].append(a)
    for i in range(h-1):
        row=lines[at];at+=1
        assert len(row)==w
        for j,b in enumerate(row):
            if b==48:link(i*w+j,(i+1)*w+j)
    for i in range(h):
        row=lines[at];at+=1
        assert len(row)==w-1
        for j,b in enumerate(row):
            if b==48:link(i*w+j,i*w+j+1)
    k=int(lines[at]);at+=1
    crops=list(zip(map(int,lines[at::2]),map(int,lines[at+1::2]),strict=True))
    assert len(crops)==k
    return t,h,w,i0*w,adj,crops

def replay(case,out):
    t,h,w,root,adj,crops=parse(case)
    n=h*w
    val=list(map(int,out.split()))
    assert val and len(val)==1+4*val[0] and 0<=val[0]<=len(crops)
    begins=[[] for _ in range(t+1)]
    ends=[[] for _ in range(t+1)]
    seen=set()
    area=early=0
    for k,r,c,p in zip(val[1::4],val[2::4],val[3::4],val[4::4],strict=True):
        assert 1<=k<=len(crops) and k not in seen and 0<=r<h and 0<=c<w
        s,d=crops[k-1]
        assert 1<=p<=s<d<=t
        begins[p].append((r*w+c,k))
        ends[d].append((r*w+c,k))
        seen.add(k)
        early+=p<s
        area+=d-s+1
    occ=[0]*n
    for day in range(1,t+1):
        # Build the free spanning tree *before* planting, then replay in decreasing
        # depth and explicitly verify each chosen path remains empty at that point.
        if begins[day]:
            depth=[-1]*n
            par=[-1]*n
            free=deque()
            if occ[root]==0:
                depth[root]=0;free.append(root)
            while free:
                v=free.popleft()
                for u in adj[v]:
                    if not occ[u] and depth[u]<0:
                        depth[u]=depth[v]+1; par[u]=v;free.append(u)
            for v,k in sorted(begins[day],key=lambda x:-depth[x[0]]):
                assert depth[v]>=0 and not occ[v],("plant",day,v,k)
                z=v
                while z!=root:
                    assert not occ[z]
                    z=par[z]
                assert not occ[root]
                occ[v]=k
        if ends[day]:
            due=dict(ends[day])
            assert len(due)==len(ends[day])
            for u,k in due.items():
                assert occ[u]==k
            # Open due cells one by one when the growing accessible component
            # reaches them. Existing crops that are not due can never be crossed.
            q=deque([root])
            visited=set()
            while q:
                v=q.popleft()
                if v in visited:continue
                visited.add(v)
                if occ[v]:
                    if v not in due:continue
                    assert due.pop(v)==occ[v]
                    occ[v]=0
                q.extend(adj[v])
            assert not due,("harvest",day,due)
    assert not any(occ)
    return 10**6*area//(t*h*w),area,early,len(seen)

def run_case(tools,work,case,row,arm):
    inp=work/"in"/row["file"]
    t=perf_counter()
    p=subprocess.run([work/arm],input=case,stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=3)
    elapsed=perf_counter()-t
    assert p.returncode==0 and elapsed<2, (row["seed"],arm,elapsed,p.stderr)
    out=work/f'{row["file"]}.{arm}.out'
    out.write_bytes(p.stdout)
    value,raw,early,planted=replay(case,p.stdout)
    q=subprocess.run([tools/"target/release/vis",inp,out],stdout=subprocess.PIPE,
                     stderr=subprocess.PIPE,check=True,timeout=8,cwd=work)
    m=re.fullmatch(rb"Score = (\d+)\s*",q.stdout)
    assert m and int(m.group(1))==value,(q.stdout,q.stderr,value)
    info=dict(cohort=row["cohort"],seed=row["seed"],d=row["d"],arm=arm,
              score=value,score_raw=raw,planted=planted,early=early,
              output_sha256=digest(p.stdout),seconds=round(elapsed,6))
    if arm=="bare":
        assert not p.stderr,p.stderr
    else:
        m=re.fullmatch(rb"GATE "+rb" ".join([rb"(\d+)"]*len(FIELDS))+rb"\s*",p.stderr)
        assert m and int(m.group(3))==raw,(p.stderr,raw)
        info.update(zip(FIELDS,map(int,m.groups()),strict=True))
        assert not info["fallback"],info
    return info

def summarize(results):
    report={}
    for group in ("dev","holdout"):
        report[group]={}
        r={a:[q for q in results if q["arm"]==a and q["cohort"]==group] for a in ARMS}
        for a,array in r.items():
            report[group][a]=dict(cases=len(array),score=sum(q["score"] for q in array),
                                  wall_max=max(q["seconds"] for q in array),
                                  wall_median=median(q["seconds"] for q in array),
                                  early=sum(q["early"] for q in array))
            report[group][a].update({k:sum(q[k] for q in array) for k in FIELDS})
        for a in ("archive","single"):
            delta=[y["score"]-x["score"] for x,y in zip(r[a],r["gate"],strict=True)]
            report[group][f"gate_vs_{a}"]=dict(
                wtl=[sum(d>0 for d in delta),sum(d==0 for d in delta),sum(d<0 for d in delta)],
                median_delta=median(delta),min_delta=min(delta),max_delta=max(delta),
                losses=[dict(seed=y["seed"],d=y["d"],delta=d,gate_accepted=y["gate_accepted"],
                             gate_net=y["gate_net"],old_refits=x["refits"],new_refits=y["refits"])
                        for x,y,d in zip(r[a],r["gate"],delta,strict=True) if d<0])
        gate, single = r["gate"], r["single"]
        report[group]["by_d"]={d:sum(y["score"]-x["score"]
                                    for x,y in zip(single,gate,strict=True) if y["d"]==d)
                               for d in range(1,5)}
    return report

def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path)
    p.add_argument("work",type=Path)
    a=p.parse_args()
    tools,work=a.tools.resolve(),a.work.resolve()
    cases=make_cases(tools,work)
    results=[];bare=[]
    for idx,row in enumerate(cases):
        case=(work/"in"/row["file"]).read_bytes()
        if row["cohort"]=="bare":
            info=run_case(tools,work,case,row,"bare")
            bare.append(info);save_csv(work/"bare.csv",bare)
            print("BARE",row["seed"],row["d"],info["score"],info["seconds"],flush=True)
            continue
        got={}
        for j in range(len(ARMS)):
            arm=ARMS[(idx+j)%len(ARMS)]
            got[arm]=run_case(tools,work,case,row,arm)
        assert len({got[a]["initial"] for a in ARMS})==1
        assert got["single"]["shared"]==got["gate"]["shared"],got
        results.extend(got[a] for a in ARMS)
        save_csv(work/"results.csv",results)
        print(row["cohort"],row["index"],row["d"]," ".join(
              f'{a}={got[a]["score"]}/{got[a]["seconds"]}' for a in ARMS),
              'opened',got["gate"]["gate_usable"],'applied',got["gate"]["gate_accepted"],
              'net',got["gate"]["gate_net"],flush=True)
    report=summarize(results)
    report["bare"]=dict(cases=len(bare),score=sum(x["score"] for x in bare),
                        max_wall=max(x["seconds"] for x in bare))
    (work/"summary.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report,indent=2),flush=True)

if __name__=="__main__":
    main()
