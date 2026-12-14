#!/usr/bin/env python3
"""Serial actual-wall equal-time AHC028 experiment, with independent replay."""
import argparse
from collections import defaultdict
import csv
import hashlib
import json
from pathlib import Path
import re
from statistics import median
import subprocess
from time import perf_counter

COHORT={"dev":8,"holdout":20,"bare":4}
STATS=("base_cost","base_sig","cost_report","final_sig","fallback","fixed","fixed_acc",
       "near","near_acc","near_gain","window","window_acc","window_gain","window_cached",
       "window_timed","rotate","rotate_acc","rotate_gain","rotation_total_span",
       "rotation_accepted_span","rotation_over6","plateau")


def sha(body):
    return hashlib.sha256(body).hexdigest()


def save(path,rows):
    with path.open("w",newline="") as f:
        w=csv.DictWriter(f,fieldnames=list(dict.fromkeys(k for r in rows for k in r)),lineterminator="\n")
        w.writeheader();w.writerows(rows)


def generate(tool,work):
    used=set(map(int,Path(__file__).with_name("older-seeds.txt").read_text().split()))
    assert len(used)==96
    rows=[]
    for name,m in COHORT.items():
        for i in range(m):
            label=f"dot-ahc028-conditioned-block-rotation-b1/{name}/{i}"
            s=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],"big")
            assert s not in used
            used.add(s)
            rows.append(dict(cohort=name,index=i,seed=s,label=label,file=f'{len(rows):04d}.txt'))
    seed=work/"seeds.txt"
    seed.write_text("".join(f'{r["seed"]}\n' for r in rows))
    subprocess.run([tool/"target/release/gen",seed],cwd=work,check=True)
    forbidden={sha(p.read_bytes()) for p in (tool/"in").glob("*.txt")}
    assert len(forbidden)==100
    for r in rows:
        h=sha((work/"in"/r["file"]).read_bytes())
        assert h not in forbidden
        forbidden.add(h);r["input_sha256"]=h
    save(work/"cases.csv",rows)
    return rows


def replay(data,ans):
    tok=data.split()
    n,m,y,x=map(int,tok[:4])
    assert n==15 and m==200 and len(tok)==4+n+m
    keys=tok[4:4+n];words=tok[4+n:]
    assert len(set(words))==m
    picks=[]
    T=0
    rows=ans.splitlines()
    assert 1<=len(rows)<=5000
    for line in rows:
        i,j=map(int,line.split())
        assert 0<=i<n and 0<=j<n
        T+=abs(y-i)+abs(x-j)+1
        picks.append(keys[i][j])
        y,x=i,j
    out=bytes(picks)
    seen=sum(w in out for w in words)
    assert seen==m,(seen,len(rows))
    return dict(score=max(10000-T,1001),cost=T,keys=len(rows),covered=seen)


def one(tool,work,row,arm):
    inp=work/"in"/row["file"];data=inp.read_bytes()
    t=perf_counter()
    x=subprocess.run([work/arm],input=data,capture_output=True,timeout=3)
    sec=perf_counter()-t
    assert x.returncode==0 and 0<sec<2,(row,arm,sec,x.stderr[:400])
    got=replay(data,x.stdout)
    out=work/(row["file"]+"."+arm+".out")
    out.write_bytes(x.stdout)
    official=subprocess.run([tool/"target/release/vis",inp,out],cwd=work,timeout=8,capture_output=True,check=True)
    assert re.fullmatch(rb"Score = "+str(got["score"]).encode()+rb"\s*",official.stdout),official.stdout
    result=dict(cohort=row["cohort"],seed=row["seed"],arm=arm,**got,
                seconds=round(sec,6),output_sha256=sha(x.stdout))
    if arm=="bare":
        assert not x.stderr
    elif arm=="frozen":
        assert re.fullmatch(rb"cost="+str(got["cost"]).encode()+rb"\s*",x.stderr),x.stderr
    else:
        m=re.fullmatch(rb"AHC028 "+rb" ".join([rb"(\d+)"]*len(STATS))+rb"\s*",x.stderr)
        assert m,x.stderr
        result.update(zip(STATS,map(int,m.groups()),strict=True))
        assert not result["fallback"] and result["cost_report"]==result["cost"]
        assert result["fixed"]==18000
        assert result["base_cost"]-result["cost"]==sum(result[k] for k in ("near_gain","window_gain","rotate_gain"))
        if arm!="base":
            assert sec>1.65 and sec<1.95
    return result


def contrast(old,new):
    pairs=list(zip(old,new,strict=True))
    assert all(a["seed"]==b["seed"] for a,b in pairs)
    gaps=[b["score"]-a["score"] for a,b in pairs]
    return dict(score_gain=sum(gaps),median_gain=median(gaps),mean_gain=sum(gaps)/len(gaps),
                cost_percent=100*(sum(b["cost"] for a,b in pairs)/sum(a["cost"] for a,b in pairs)-1),
                min_gain=min(gaps),max_gain=max(gaps),
                wtl=[sum(d>0 for d in gaps),sum(d==0 for d in gaps),sum(d<0 for d in gaps)],
                losses=[dict(seed=b["seed"],control=a["score"],candidate=b["score"],gain=d,
                             control_keys=a["keys"],candidate_keys=b["keys"])
                        for d,(a,b) in zip(gaps,pairs) if d<0])


def summarize(rows):
    buckets=defaultdict(list)
    for r in rows:buckets[r["arm"]].append(r)
    report={}
    for arm,z in buckets.items():
        x=dict(cases=len(z),max_time=max(t["seconds"] for t in z),
               median_time=median(t["seconds"] for t in z),max_keys=max(t["keys"] for t in z))
        for k in ("score","cost","keys")+STATS[5:]:
            x[k]=sum(t.get(k,0) for t in z)
        report[arm]=x
    for old,new in (("frozen","base"),("frozen","window"),("frozen","cheap"),("frozen","rotation"),
                    ("window","cheap"),("window","rotation"),("cheap","rotation")):
        if old in buckets and new in buckets:
            report[new+"_vs_"+old]=contrast(buckets[old],buckets[new])
    return report


def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path)
    p.add_argument("work",type=Path)
    p.add_argument("--part",choices=("dev","holdout","bare","all"),default="all")
    p.add_argument("--generate-only",action="store_true")
    a=p.parse_args()
    tool,work=a.tools.resolve(),a.work.resolve()
    if a.generate_only:
        generate(tool,work);return
    if (work/"cases.csv").exists():
        with (work/"cases.csv").open() as f: cases=list(csv.DictReader(f))
    else:cases=generate(tool,work)
    for cohort in COHORT:
        if a.part not in (cohort,"all"):continue
        if cohort=="dev":arms=("frozen","base","window","cheap","rotation")
        elif cohort=="holdout":arms=("frozen","window","cheap","rotation")
        else:arms=("bare",)
        rows=[]
        for i,r in enumerate(x for x in cases if x["cohort"]==cohort):
            b={}
            for j in range(len(arms)):
                arm=arms[(i+j)%len(arms)]
                b[arm]=one(tool,work,r,arm)
            if cohort!="bare":
                l=[b[x] for x in arms if x!="frozen"]
                assert len({(t["base_cost"],t["base_sig"],t["fixed_acc"]) for t in l})==1
                assert l[0]["base_cost"]==b["frozen"]["cost"],r
                if cohort=="dev":
                    assert b["base"]["output_sha256"]==b["frozen"]["output_sha256"],r
            rows.extend(b[name] for name in arms)
            save(work/(cohort+".csv"),rows)
            print(cohort,r["seed"]," ".join(f'{arm}={b[arm]["score"]}/{b[arm]["keys"]}/{b[arm]["seconds"]}'
                                          for arm in arms),flush=True)
        report=summarize(rows)
        (work/(cohort+"-summary.json")).write_text(json.dumps(report,indent=2)+"\n")
        print(json.dumps(report,indent=2),flush=True)


if __name__=="__main__":
    main()
