#!/usr/bin/env python3
"""Official paired evaluation and independent arm replay."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
from statistics import median
import subprocess
from time import perf_counter

SIZE={"dev":6,"holdout":20,"bare":4}
STATS=("before","anchors","after","groups","last_groups","ambiguous","proposals","legal","strict","plateau")

def sha(b):
    return hashlib.sha256(b).hexdigest()

def write(path,rows):
    with path.open("w",newline="") as f:
        w=csv.DictWriter(f,list(dict.fromkeys(k for r in rows for k in r)),lineterminator="\n")
        w.writeheader();w.writerows(rows)

def gen(tools,work,system):
    prior=Path(__file__).parent/"previous-research-seeds.txt"
    seen=set()
    for f,n in ((prior,64),(tools/"seeds.txt",100),(system,2000)):
        seq=list(map(int,f.read_text().split()))
        assert len(seq)==len(set(seq))==n and not seen.intersection(seq)
        seen.update(seq)
    cases=[]
    for kind,n in SIZE.items():
        for i in range(n):
            label=f"dot-ahc038-event-reanchor-v1/{kind}/{i}"
            seed=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],"big")
            assert seed not in seen
            seen.add(seed)
            cases.append(dict(seed=seed,cohort=kind,idx=i,label=label,file=f"{len(cases):04d}.txt"))
    df=work/"generated-seeds.txt"
    df.write_text("".join(f"{c['seed']}\n" for c in cases))
    subprocess.run([tools/"target/release/gen",df],cwd=work,check=True)
    seen={sha(p.read_bytes()) for p in (tools/"in").glob("*.txt")}
    assert len(seen)==100
    for c in cases:
        data=(work/"in"/c["file"]).read_bytes()
        n,m,v=map(int,data.splitlines()[0].split())
        assert 15<=n<=30 and 5<=v<=15
        z=sha(data);assert z not in seen
        seen.add(z);c.update(input_sha256=z,n=n,m=m,v=v)
    write(work/"cases.csv",cases)

def replay(cell,sol):
    n,m,allowance,*board=cell.split()
    n,m,allowance=map(int,(n,m,allowance))
    occupied={(r,c) for r,row in enumerate(board[:n]) for c,z in enumerate(row) if z==49}
    target={(r,c) for r,row in enumerate(board[n:]) for c,z in enumerate(row) if z==49}
    assert len(occupied)==len(target)==m
    lines=sol.decode("ascii").splitlines()
    v,=map(int,lines[0].split())
    assert 1<=v<=allowance and len(lines)>=v+1
    parent=[-1];length=[0]
    leaves=set(range(v))
    for i in range(1,v):
        x,y=map(int,lines[i].split())
        assert 0<=x<i and 1<=y<n
        leaves.discard(x);parent.append(x);length.append(y)
    r,c=map(int,lines[v].split())
    inbound=lambda a,b:0<=a<n and 0<=b<n
    assert inbound(r,c)
    last=[0]*v
    held=set()
    dr,dc=(0,1,0,-1),(1,0,-1,0)
    root={".":(0,0),"U":(-1,0),"D":(1,0),"L":(0,-1),"R":(0,1)}
    orientation={".":0,"L":3,"R":1}
    turns=len(lines)-1-v
    assert 0<=turns<=100000
    all_events=[[] for _ in range(v)]
    groups=[]
    roots=0
    for line in lines[v+1:]:
        assert len(line)==2*v and line[0] in root
        rr,cc=root[line[0]]
        r+=rr;c+=cc;roots+=line[0]!="."
        assert inbound(r,c)
        points=[(r,c)]
        absolute=[0]*v
        for j,k in enumerate(line[1:v],start=1):
            last[j]=(last[j]+orientation[k])%4
            f=parent[j]
            absolute[j]=d=(absolute[f]+last[j])%4
            x,y=points[f]
            points.append((x+dr[d]*length[j],y+dc[d]*length[j]))
        q=[]
        for j,s in enumerate(line[v:]):
            if s==".":continue
            assert s=="P" and j in leaves and inbound(*points[j])
            h=points[j]
            if j in held:
                assert h not in occupied
                occupied.add(h);held.remove(j);act=1
            else:
                assert h in occupied
                occupied.remove(h);held.add(j);act=0
            all_events[j].append([act,*h]);q.append([j,act,*h])
        if q:groups.append(q)
    missing=len(target-occupied)
    assert missing==0 and not held and occupied==target
    canonical=lambda x:sha(json.dumps(x,separators=(",",":")).encode())
    return dict(score=turns,turns=turns,missing=missing,root_moves=roots,
                event_groups=len(groups),events=canonical(all_events),group_order=canonical(groups),
                output_sha256=sha(sol))

def trial(tools,work,c,k):
    case=work/"in"/c["file"]
    raw=case.read_bytes();assert c["input_sha256"]==sha(raw)
    args=[work/k]
    if k in ("anchors","rewrite"):args.append(work/(c["file"]+".control.out"))
    start=perf_counter()
    a=subprocess.run(args,input=raw,capture_output=True,check=True,timeout=3)
    secs=perf_counter()-start
    assert secs<3,(secs,k,c)
    r=replay(raw,a.stdout)
    if k=="legacy":assert a.stderr.strip()==f"Model = {r['score']}".encode()
    elif k=="bare":assert not a.stderr
    else:
        m=re.fullmatch(rb"Study = "+rb" ".join([rb"(\d+)"]*len(STATS))+rb"\s*",a.stderr)
        assert m is not None,a.stderr
        r.update(zip(STATS,map(int,m.groups()),strict=True))
        assert r["after"]==r["score"]<=r["anchors"]<=r["before"]
    out=work/(c["file"]+"."+k+".out")
    out.write_bytes(a.stdout)
    vis=subprocess.run([tools/"target/release/vis",case,out],cwd=work,
                       capture_output=True,check=True,timeout=18)
    assert re.fullmatch(rb"Score = (\d+)\s*",vis.stdout.strip()+vis.stderr.strip()) is not None,vis
    assert f"Score = {r['score']}".encode() in (vis.stdout.strip(),vis.stderr.strip()),(c,k,vis)
    r.update(seconds=round(secs,6),arm=k,cohort=c["cohort"],seed=c["seed"],
             input_sha256=c["input_sha256"],n=int(c["n"]),m=int(c["m"]),v=int(c["v"]))
    return r

def cmp(a,b):
    q=list(zip(a,b,strict=True))
    assert all(x["seed"]==y["seed"] and x["input_sha256"]==y["input_sha256"] for x,y in q)
    d=[y["score"]-x["score"] for x,y in q]
    return dict(delta=sum(d),rel=sum(d)/sum(x["score"] for x,y in q),median_delta=median(d),
                wtl=[sum(z<0 for z in d),d.count(0),sum(z>0 for z in d)],best=min(d),worst=max(d),
                losses=[dict(seed=x["seed"],n=x["n"],v=x["v"],score_from=x["score"],score_to=y["score"])
                        for x,y in q if y["score"]>x["score"]])

def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path);p.add_argument("work",type=Path)
    p.add_argument("cohort",choices=["generate",*SIZE])
    p.add_argument("--system-seeds",type=Path)
    a=p.parse_args()
    tools,work=a.tools.resolve(),a.work.resolve()
    if a.cohort=="generate":gen(tools,work,a.system_seeds);return
    with (work/"cases.csv").open() as f:cases=[r for r in csv.DictReader(f) if r["cohort"]==a.cohort]
    primary=("legacy","control","joint") if a.cohort!="bare" else ("legacy","control","bare")
    all_arms=primary+("anchors","rewrite") if a.cohort!="bare" else primary
    data=[]
    for i,c in enumerate(cases):
        q={}
        for j in range(len(primary)):
            k=primary[(i+j)%len(primary)]
            q[k]=trial(tools,work,c,k)
        if a.cohort!="bare":
            for k in ("anchors","rewrite"):
                q[k]=trial(tools,work,c,k)
                assert q[k]["events"]==q["control"]["events"]
                assert q[k]["before"]==q["control"]["score"]
            assert q["anchors"]["group_order"]==q["control"]["group_order"]
            assert q["rewrite"]["anchors"]==q["anchors"]["score"]
        data.extend(q[k] for k in all_arms)
        write(work/(a.cohort+".csv"),data)
        print(c["seed"]," ".join(f"{k}={q[k]['score']}/{q[k].get('before',0)}/{q[k]['seconds']:.4f}" for k in all_arms),flush=True)
    summary={}
    by=lambda k:[r for r in data if r["arm"]==k]
    for k in all_arms:
        l=by(k)
        summary[k]=dict(n=len(l),score=sum(r["score"] for r in l),root_moves=sum(r["root_moves"] for r in l),
            event_groups=sum(r["event_groups"] for r in l),max_seconds=max(r["seconds"] for r in l),
            median_seconds=median(r["seconds"] for r in l),ambiguous=sum(r.get("ambiguous",0) for r in l),
            proposals=sum(r.get("proposals",0) for r in l),legal=sum(r.get("legal",0) for r in l),
            strict=sum(r.get("strict",0) for r in l),plateau=sum(r.get("plateau",0) for r in l),
            before=sum(r.get("before",0) for r in l))
    for x,y in (("legacy","control"),("control","anchors"),("control","rewrite"),("anchors","rewrite"),
                ("control","joint"),("legacy","joint"),("control","bare"),("legacy","bare")):
        if x in all_arms and y in all_arms:summary[y+"_vs_"+x]=cmp(by(x),by(y))
    (work/(a.cohort+"-summary.json")).write_text(json.dumps(summary,indent=2)+"\n")
    print(json.dumps(summary,indent=2))
if __name__=="__main__":main()
