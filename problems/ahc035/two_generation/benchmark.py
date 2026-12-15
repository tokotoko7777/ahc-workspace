#!/usr/bin/env python3
"""Pair official hidden masks; validate all placements with independent replay."""
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import signal
from statistics import mean, median
import subprocess
from time import perf_counter

PARTS={"dev":8,"holdout":36,"bare":4}
LOG=("model_ceiling","model_t8","model_t9","model_best","options","scenarios","continuations","decision",
     "matched_one","expected_milli","se_milli","probe_ms","changed_from_matched_one")

def digest(x):return hashlib.sha256(x).hexdigest()

def write(path,rows):
    with path.open("w",newline="") as f:
        w=csv.DictWriter(f,list(dict.fromkeys(k for r in rows for k in r)),lineterminator="\n")
        w.writeheader();w.writerows(rows)

def make_inputs(tools,work):
    old=set()
    for family in ("tail-selection-v1","exact-final-cdf-v1"):
        for part in ("dev","holdout"):
            for k in range(36):
                z=hashlib.sha256(f"ahc035/{family}/{part}/{k}".encode()).digest()
                old.add(int.from_bytes(z[:8],"little"))
    official=set(map(int,(tools/"seeds.txt").read_text().split()))
    assert len(old)==144 and len(official)==100 and official.isdisjoint(old)
    previous=old|official
    records=[]
    for part,num in PARTS.items():
        for k in range(num):
            text=f"dot-ahc035-adaptive-final-rollout-b1/{part}/{k}"
            seed=int.from_bytes(hashlib.sha256(text.encode()).digest()[:8],"big")
            assert seed not in previous;previous.add(seed)
            records.append(dict(cohort=part,index=k,label=text,seed=seed,file=f"{len(records):04d}.txt"))
    sd=work/"seeds.txt";sd.write_text("".join(f"{r['seed']}\n" for r in records))
    subprocess.run([tools/"target/release/gen",sd],cwd=work,check=True)
    hashes={digest(p.read_bytes()) for p in (tools/"in").glob("*.txt")}
    assert len(hashes)==100
    for row in records:
        raw=(work/"in"/row["file"]).read_bytes()
        t=raw.split()
        assert len(t)==3+60*15+10*60
        z=digest(raw);assert z not in hashes
        hashes.add(z);row["input_sha256"]=z
        row["initial_sha256"]=digest(b" ".join(t[:903]))
        row["official_masks_sha256"]=digest(b" ".join(t[903:]))
    write(work/"cases.csv",records)
    return records

def replay(data,output):
    t=data.split();n,m,T=map(int,t[:3])
    assert (n,m,T)==(6,15,10) and len(t)==1503
    values=[tuple(map(int,t[3+15*i:3+15*(i+1)])) for i in range(60)]
    initial=sum(map(max,zip(*values)))
    assert initial>0
    sched=[list(map(int,row.split())) for row in output.splitlines()]
    assert len(sched)==60 and all(len(row)==6 for row in sched)
    # Enumerate endpoints without borrowing the solver's edge order.
    edges=[]
    for dx,dy in ((1,0),(0,1)):
        for y in range(6-dy):
            for x in range(6-dx):
                edges.append(((x,y),(x+dx,y+dy)))
    best=[];ceil=[]
    for current in range(10):
        board={(x,y):sched[current*6+y][x] for y in range(6) for x in range(6)}
        assert len(set(board.values()))==36 and all(0<=a<60 for a in board.values())
        born=[]
        for i,(cell,neighbor) in enumerate(edges):
            f=t[903+current*60+i]
            assert len(f)==15 and set(f)<={48,49}
            father,mother=values[board[cell]],values[board[neighbor]]
            born.append(tuple(mother[j] if c==49 else father[j] for j,c in enumerate(f)))
        values=born
        best.append(max(map(sum,values)));ceil.append(sum(map(max,zip(*values))))
    outcome=(2*10**6*best[-1]+initial)//(2*initial)
    return dict(score=outcome,initial=initial,best=best[-1],t8=best[7],t9=best[8],
                final_ceiling=ceil[-1],t8_ceiling=ceil[7],t9_ceiling=ceil[8],
                prefix_sha256=digest(b"\n".join(output.splitlines()[:48])),
                decision_sha256=digest(b"\n".join(output.splitlines()[48:54])),
                output_sha256=digest(output),masks_sha256=digest(b" ".join(t[903:])))

def run(tester,binary,data):
    start=perf_counter()
    with subprocess.Popen([tester,binary],stdin=subprocess.PIPE,stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE,start_new_session=True) as p:
        try:a,b=p.communicate(data,timeout=2)
        except subprocess.TimeoutExpired:
            os.killpg(p.pid,signal.SIGKILL);p.communicate()
            raise
        dt=perf_counter()-start
        assert p.returncode==0 and dt<2,(binary,p.returncode,dt,b)
    return a,b,dt

def result(tools,work,row,arm):
    file=work/"in"/row["file"];data=file.read_bytes()
    out,err,secs=run(tools/"target/release/tester",work/arm,data)
    r=replay(data,out)
    assert r["masks_sha256"]==row["official_masks_sha256"]
    (work/(row["file"]+"."+arm+".out")).write_bytes(out)
    pattern=rb"\[ROLL "+rb" ".join([rb"(\d+)"]*len(LOG))+rb"\]"
    # Tester and child share stderr. A child frame can land between the
    # Rust formatting of 'Score = ' and the decimal number.
    got=list(re.finditer(pattern,err))
    stripped=re.sub(pattern,b"",err)
    score=re.fullmatch(rb"Score = (\d+)\s*",stripped.strip())
    assert score and int(score[1])==r["score"],(arm,err,row)
    if arm in ("prior","bare"):
        assert not got
    else:
        assert len(got)==1,(arm,err)
        r.update(zip(LOG,map(int,got[0].groups()),strict=True))
        assert all(r["model_"+k]==r[k] for k in ("initial","t8","t9","best") if "model_"+k in LOG)
        assert r["model_ceiling"]==r["initial"]
        if arm in ("one","two"):assert r["options"]>=1
        if arm=="two":assert r["continuations"]>=r["options"]*r["scenarios"]
        if arm=="one":assert r["decision"]==r["matched_one"]
    r.update(seconds=round(secs,6),arm=arm,seed=row["seed"],cohort=row["cohort"])
    return r

def cmp(x,y):
    t=list(zip(x,y,strict=True))
    assert all(a["seed"]==b["seed"] and a["masks_sha256"]==b["masks_sha256"] for a,b in t)
    d=[b["score"]-a["score"] for a,b in t]
    return dict(delta=sum(d),relative=sum(d)/sum(a["score"] for a,b in t),mean_difference=mean(d),
                median_delta=median(d),wtl=[sum(x>0 for x in d),d.count(0),sum(x<0 for x in d)],
                worst=min(d),best=max(d),unchanged_t8_layout=sum(a["decision_sha256"]==b["decision_sha256"] for a,b in t),
                losses=[dict(seed=b["seed"],score_from=a["score"],score_to=b["score"],delta=z,
                             prefix=a["prefix_sha256"],t9_from=a["t9"],t9_to=b["t9"]) for (a,b),z in zip(t,d) if z<0])

def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path);p.add_argument("work",type=Path)
    p.add_argument("cohort",choices=["generate",*PARTS]);p.add_argument("--arms",default="")
    a=p.parse_args();tools,work=a.tools.resolve(),a.work.resolve()
    f=work/"cases.csv"
    if a.cohort=="generate":make_inputs(tools,work);return
    with f.open() as h:cases=[r for r in csv.DictReader(h) if r["cohort"]==a.cohort]
    arms=a.arms.split(",") if a.arms else (["prior","bare"] if a.cohort=="bare"
          else ["prior","copy","one","two","long"] if a.cohort=="dev"
          else ["prior","one","two","long"])
    data=[]
    for i,row in enumerate(cases):
        q={}
        for j in range(len(arms)):
            k=arms[(i+j)%len(arms)];q[k]=result(tools,work,row,k)
        assert len({r["prefix_sha256"] for r in q.values()})==1,(i,arms)
        if "copy" in q:assert q["copy"]["output_sha256"]==q["prior"]["output_sha256"]
        if "one" in q and "two" in q:assert q["one"]["options"]==q["two"]["options"]
        data.extend(q[k] for k in arms)
        write(work/(a.cohort+".csv"),data)
        print(row["seed"]," ".join(f"{k}={q[k]['score']}/{q[k].get('scenarios',0)}/{q[k]['seconds']:.4f}" for k in arms),flush=True)
    summary={}
    by=lambda k:[r for r in data if r["arm"]==k]
    for k in arms:
        r=by(k)
        summary[k]=dict(n=len(r),max_time=max(x["seconds"] for x in r),median_time=median(x["seconds"] for x in r),
                        score=sum(x["score"] for x in r),mean_score=mean(x["score"] for x in r),
                        mean_t9=mean(x["t9"] for x in r),mean_t9_ceiling=mean(x["t9_ceiling"] for x in r),
                        mean_final_ceiling=mean(x["final_ceiling"] for x in r),
                        chosen=sum(x.get("decision",0)>0 for x in r),
                        min_scenarios=min(x.get("scenarios",0) for x in r),
                        median_scenarios=median(x.get("scenarios",0) for x in r),
                        changed=sum(x.get("changed_from_matched_one",0) for x in r),
                        complete_continuations=sum(x.get("scenarios",0)*x.get("options",0) for x in r) if k=="two" else 0)
    for x,y in (("prior","one"),("prior","two"),("prior","long"),("one","two"),("long","two"),("long","one"),("prior","bare")):
        if x in arms and y in arms:summary[y+"_vs_"+x]=cmp(by(x),by(y))
    (work/(a.cohort+"-summary.json")).write_text(json.dumps(summary,indent=2)+"\n")
    print(json.dumps({k:{q:v for q,v in d.items() if q!="losses"} for k,d in summary.items()},indent=2))
if __name__=="__main__":main()
