#!/usr/bin/env python3
"""AHC031 official absolute cost, independent union-of-boundary bitsets."""
import argparse
from collections import defaultdict
import csv
import hashlib
import json
from pathlib import Path
import re
from statistics import mean, median
import subprocess
from time import perf_counter

COHORT={"dev":8,"holdout":20,"bare":4}
TAGS=("base","base_area","base_h","base_v","model","model_area","model_h","model_v",
      "source","blocks","forced","fixed_trials","block_trials","pruned","aligned","updates",
      "tries","duplicate","phase_cut","cached")


def sha(x):
    return hashlib.sha256(x).hexdigest()


def save(p,rows):
    with p.open("w",newline="") as f:
        w=csv.DictWriter(f,fieldnames=list(dict.fromkeys(k for r in rows for k in r)),lineterminator="\n")
        w.writeheader();w.writerows(rows)


def generate(tool,work):
    o=set(map(int,Path(__file__).with_name("older-seeds.txt").read_text().split()))
    s=set(map(int,(tool.parent/"system_seeds.txt").read_text().split()))
    assert len(o)==92 and len(s)==2000 and o.isdisjoint(s)
    used=o|s;rows=[]
    for cohort,n in COHORT.items():
        for j in range(n):
            label=f"dot-ahc031-consecutive-width-regimes-b1/{cohort}/{j}"
            k=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],"big")
            assert k not in used
            used.add(k)
            rows.append(dict(cohort=cohort,index=j,seed=k,label=label,file=f'{len(rows):04d}.txt'))
    key=work/"seeds.txt"
    key.write_text("".join(f"{r['seed']}\n" for r in rows))
    subprocess.run([tool/"target/release/gen",key],cwd=work,check=True)
    forbid={sha(z.read_bytes()) for z in (tool/"in").glob("*.txt")}
    assert len(forbid)==100
    for r in rows:
        h=sha((work/"in"/r["file"]).read_bytes())
        assert h not in forbid
        forbid.add(h);r["input_sha256"]=h
    save(work/"cases.csv",rows)
    return rows


def replay(inp,answer):
    w,d,n,*req=map(int,inp.split())
    coord=list(map(int,answer.split()))
    assert 5<=d<=50 and 5<=n<=50 and w==1000
    assert len(req)==d*n and len(coord)==4*d*n
    area=0;h=v=0;unch=0;full_days=0;old=None
    partitions=[]; widths=[]
    for a in range(d):
        horizontal={};vertical={}
        seg=[]
        for j in range(n):
            pos=a*n+j
            y0,x0,y1,x1=coord[4*pos:4*pos+4]
            assert 0<=y0<y1<=w and 0<=x0<x1<=w
            for l,t,r,b in seg:
                assert max(l,y0)>=min(r,y1) or max(t,x0)>=min(b,x1),(a,j)
            seg.append((y0,x0,y1,x1))
            area+=100*max(0,req[pos]-(y1-y0)*(x1-x0))
            for y in (y0,y1):
                if 0<y<w:horizontal[y]=horizontal.get(y,0)|(((1<<(x1-x0))-1)<<x0)
            for x in (x0,x1):
                if 0<x<w:vertical[x]=vertical.get(x,0)|(((1<<(y1-y0))-1)<<y0)
        partition=tuple(i for i in range(1,n) if seg[i-1][1::2]!=seg[i][1::2])
        partitions.append(partition); widths.append(tuple(sorted(vertical)))
        full_days+=sum((y1-y0)*(x1-x0) for y0,x0,y1,x1 in seg)==w*w
        if a:
            hh=sum((horizontal.get(k,0)^old[0].get(k,0)).bit_count()
                   for k in horizontal.keys()|old[0].keys())
            vv=sum((vertical.get(k,0)^old[1].get(k,0)).bit_count()
                   for k in vertical.keys()|old[1].keys())
            h+=hh;v+=vv;unch+=not vv
        old=(horizontal,vertical)
    assert full_days==d and len(set(partitions))==1  # common sorted groups in all study arms
    slack=[w*w-sum(req[i*n:(i+1)*n]) for i in range(d)]
    return dict(score=1+area+h+v,area=area,h=h,v=v,d=d,n=n,min_slack=min(slack),
                mean_slack=round(mean(slack),3),cols=len(partitions[0])+1,unchanged_vertical_days=unch,
                regimes_actual=1+sum(x!=y for x,y in zip(widths,widths[1:])),
                group_sha256=sha(json.dumps(partitions[0]).encode()))


def one(tool,work,case,arm):
    ip=work/"in"/case["file"]
    data=ip.read_bytes()
    start=perf_counter()
    r=subprocess.run([work/arm],input=data,capture_output=True,timeout=4)
    elapsed=perf_counter()-start
    assert 0<elapsed<3 and r.returncode==0,(case,arm,elapsed,r.stderr[:300])
    scores=replay(data,r.stdout)
    dest=work/(case["file"]+"."+arm+".out")
    dest.write_bytes(r.stdout)
    o=subprocess.run([tool/"target/release/vis",ip,dest],cwd=work,capture_output=True,check=True,timeout=10)
    assert re.search(rb"Score = (\d+)",o.stdout+o.stderr).group(1)==str(scores["score"]).encode()
    scores.update(cohort=case["cohort"],seed=case["seed"],arm=arm,seconds=round(elapsed,6),output_sha256=sha(r.stdout))
    if arm=="frozen":
        assert re.fullmatch(rb"Model = "+str(scores["score"]).encode()+rb"\s*",r.stderr)
    elif arm=="bare":
        assert not r.stderr
    else:
        t=re.fullmatch(rb"REGIMES "+rb" ".join([rb"(\d+)"]*len(TAGS))+rb"\s*",r.stderr)
        assert t,(arm,r.stderr)
        scores.update(zip(TAGS,map(int,t.groups()),strict=True))
        assert all(scores[k]==scores["model_"+k] for k in ("area","h","v"))
        assert scores["model"]==scores["score"]<=scores["base"]
        if arm=="static":assert scores["v"]==0
        if arm in ("static","mobile") and scores["score"]>1:assert elapsed>2.07
    return scores


def compare(a,b):
    z=list(zip(a,b,strict=True))
    assert all(x["seed"]==y["seed"] for x,y in z)
    delta=[y["score"]-x["score"] for x,y in z]
    ratio=[y["score"]/x["score"] for x,y in z]
    return dict(n=len(z),delta=sum(delta),wtl=[sum(t<0 for t in delta),sum(t==0 for t in delta),sum(t>0 for t in delta)],
                median_delta=median(delta),worst_delta=max(delta),median_ratio=median(ratio),mean_ratio=mean(ratio),
                area_delta=sum(y["area"]-x["area"] for x,y in z),h_delta=sum(y["h"]-x["h"] for x,y in z),
                v_delta=sum(y["v"]-x["v"] for x,y in z),
                losses=[dict(seed=y["seed"],d=y["d"],n=y["n"],slack=y["min_slack"],old=x["score"],new=y["score"],
                             area_old=x["area"],area_new=y["area"],h_old=x["h"],h_new=y["h"],v_new=y["v"],delta=t)
                         for (x,y),t in zip(z,delta) if t>0])


def summarize(rows):
    v=defaultdict(list)
    for r in rows:v[r["arm"]].append(r)
    o={}
    for k,a in v.items():
        z=dict(cases=len(a),optima=sum(t["score"]==1 for t in a),area_zero=sum(t["area"]==0 for t in a),
               max_wall=max(t["seconds"] for t in a),median_wall=median(t["seconds"] for t in a),
               median_score=median(t["score"] for t in a),var_width_cases=sum(t["v"]>0 for t in a))
        for t in ("score","area","h","v","regimes_actual","fixed_trials","block_trials","pruned","aligned","updates","tries","duplicate","cached"):
            z[t]=sum(r.get(t,0) for r in a)
        o[k]=z
    for x,y in (("frozen","static"),("frozen","mobile"),("fixedstart","blockstart"),("static","mobile")):
        if x not in v or y not in v:continue
        z=compare(v[x],v[y])
        z["slack"]={}
        def group(t):return "tight" if t["min_slack"]<5000 else "middle" if t["min_slack"]<50000 else "large"
        for g in sorted({group(t) for t in v[x]}):
            a,b=(list(t for t in v[k] if group(t)==g) for k in (x,y))
            z["slack"][g]=compare(a,b)
        o[y+"_vs_"+x]=z
    return o


def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path);p.add_argument("work",type=Path)
    p.add_argument("--part",choices=("dev","holdout","bare","all"),default="all")
    p.add_argument("--generate-only",action="store_true")
    a=p.parse_args();tool,work=a.tools.resolve(),a.work.resolve()
    if a.generate_only:generate(tool,work);return
    if (work/"cases.csv").exists():
        with (work/"cases.csv").open() as f:cases=list(csv.DictReader(f))
    else:cases=generate(tool,work)
    for g in COHORT:
        if a.part not in (g,"all"):continue
        if g=="dev":arms=("frozen","base","fixedstart","blockstart","static","mobile")
        elif g=="holdout":arms=("frozen","fixedstart","blockstart","static","mobile")
        else:arms=("bare",)
        out=[]
        for i,r in enumerate(z for z in cases if z["cohort"]==g):
            found={}
            for j in range(len(arms)):
                n=arms[(i+j)%len(arms)]
                found[n]=one(tool,work,r,n)
            if g!="bare":
                assert {found[b]["base"] for b in arms if b!="frozen"}=={found["frozen"]["score"]}
                assert len({found[n]["group_sha256"] for n in ("frozen","fixedstart","blockstart")})==1
                assert found["blockstart"]["score"]<=found["fixedstart"]["score"]
                if g=="dev":assert found["base"]["output_sha256"]==found["frozen"]["output_sha256"]
            out.extend(found[n] for n in arms)
            save(work/(g+".csv"),out)
            print(g,r["seed"]," ".join(f"{k}={found[k]['score']}/{found[k]['area']}/{found[k]['v']}/{found[k]['seconds']}"
                                       for k in arms),flush=True)
        z=summarize(out)
        (work/(g+"-summary.json")).write_text(json.dumps(z,indent=2)+"\n")
        print(json.dumps({a:{k:v for k,v in b.items() if k not in ("slack","losses")} for a,b in z.items()},indent=2),flush=True)


if __name__=="__main__":
    main()
