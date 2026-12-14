#!/usr/bin/env python3
"""Confirmed absolute AHC026 score, with an independent full execution replay."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
from statistics import median
import subprocess
from time import perf_counter

COHORT={"dev":8,"holdout":20,"bare":4}
ARMS=("archive","fixed","restarts","bridge")
STATS=("base","fixed","best_raw","best_parent","prefix_signature","evals","rollouts","late_rollouts",
       "scans","rewrites","whole","partial","bounce","savings","op_cap","deadline","fallback")

def sha(data):
    return hashlib.sha256(data).hexdigest()

def save(path,rows):
    with path.open("w",newline="") as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator="\n")
        w.writeheader()
        w.writerows(rows)

def generate(tools,work,tag="f1",older=()):
    used=set(map(int,Path(__file__).with_name("older-seeds.txt").read_text().split()))
    assert len(used)==72
    used.update(older)
    rows=[]
    for g,count in COHORT.items():
        for i in range(count):
            label=f"dot-ahc026-certified-bridge-{tag}/{g}/{i}"
            seed=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],"big")
            assert seed not in used
            used.add(seed)
            rows.append(dict(cohort=g,index=i,seed=seed,label=label,file=f'{len(rows):04d}.txt'))
    (work/"seeds.txt").write_text("".join(f'{r["seed"]}\n' for r in rows))
    subprocess.run([tools/"target/release/gen",work/"seeds.txt"],cwd=work,check=True)
    seen={sha(p.read_bytes()) for p in (tools/"in").glob("*.txt")}
    assert len(seen)==100
    for r in rows:
        k=sha((work/"in"/r["file"]).read_bytes())
        assert k not in seen
        seen.add(k)
        r["input_sha256"]=k
    save(work/"cases.csv",rows)
    return rows

def replay(source,answer):
    n,m,*ids=map(int,source.split())
    assert n==200 and m==10 and sorted(ids)==list(range(1,n+1))
    h=n//m; piles=[ids[i*h:(i+1)*h] for i in range(m)]
    expected=1; moves=moved=0
    lines=answer.splitlines()
    assert 0<len(lines)<=5000
    for line in lines:
        box,dest=map(int,line.split())
        assert 1<=box<=n and 0<=dest<=m
        found=[i for i,s in enumerate(piles) if box in s]
        assert len(found)==1
        pos=found[0]
        s=piles[pos]
        if dest==0:
            assert s[-1]==box and box==expected
            s.pop()
            expected+=1
        else:
            assert pos!=dest-1
            start=s.index(box)
            moved+=len(s)-start
            moves+=1
            piles[dest-1].extend(s[start:])
            del s[start:]
    assert expected==n+1 and not any(piles)
    e=moved+moves
    return dict(score=max(1,10000-e),energy=e,moves=moves,moved_boxes=moved,commands=len(lines))

def scored(tools,work,row,arm):
    inp=work/"in"/row["file"]
    data=inp.read_bytes()
    start=perf_counter()
    r=subprocess.run([work/arm],input=data,capture_output=True,timeout=3)
    elapsed=perf_counter()-start
    assert r.returncode==0 and elapsed<2,(row,arm,elapsed,r.stderr)
    verified=replay(data,r.stdout)
    out=work/f'{row["file"]}.{arm}.out'
    out.write_bytes(r.stdout)
    ok=subprocess.run([tools/"target/release/vis",inp,out],cwd=work,check=True,timeout=8,capture_output=True)
    assert re.fullmatch(rb"Score = "+str(verified["score"]).encode()+rb"\s*",ok.stdout),ok.stdout
    record=dict(cohort=row["cohort"],seed=row["seed"],arm=arm,**verified,
                seconds=round(elapsed,6),output_sha256=sha(r.stdout))
    if arm=="bare":
        assert not r.stderr,r.stderr
    else:
        m=re.fullmatch(rb"SHORTCUT "+rb" ".join([rb"(\d+)"]*len(STATS))+rb"\s*",r.stderr)
        assert m,r.stderr
        record.update(zip(STATS,map(int,m.groups()),strict=True))
        assert record["energy"]<=record["base"] and not record["op_cap"] and not record["fallback"]
        if arm=="fixed":
            assert record["energy"]==record["base"]-record["savings"]
        if arm=="restarts":
            assert record["energy"]==record["best_raw"]
        if arm=="bridge":
            assert record["energy"]<=record["best_raw"]
    return record

def totals(results,bare):
    data={}
    for group in ("dev","holdout"):
        r={a:[x for x in results if x["cohort"]==group and x["arm"]==a] for a in ARMS}
        b={}
        for a,rows in r.items():
            b[a]=dict(cases=len(rows),score=sum(x["score"] for x in rows),
                      energy=sum(x["energy"] for x in rows),
                      moves=sum(x["moves"] for x in rows),
                      moved_boxes=sum(x["moved_boxes"] for x in rows),
                      commands=sum(x["commands"] for x in rows),
                      max_wall=max(x["seconds"] for x in rows),
                      median_wall=median(x["seconds"] for x in rows))
            for f in ("rollouts","evals","scans","rewrites","whole","partial","bounce","savings",
                      "op_cap","deadline","fallback"):
                b[a][f]=sum(x[f] for x in rows)
            b[a]["winning_parent_savings"]=sum(x["best_parent"]-x["energy"] for x in rows)
        for a,dst in (("archive","fixed"),("restarts","bridge"),("archive","bridge")):
            delta=[y["score"]-x["score"] for x,y in zip(r[a],r[dst],strict=True)]
            b[f"{dst}_vs_{a}"]=dict(
                wtl=[sum(x>0 for x in delta),sum(x==0 for x in delta),sum(x<0 for x in delta)],
                sum_change=sum(delta),median_change=median(delta),
                min_change=min(delta),max_change=max(delta),
                losses=[dict(seed=y["seed"],old=x["energy"],new=y["energy"],delta=d,
                             raw=y["best_raw"],raw_parent=y["best_parent"])
                        for x,y,d in zip(r[a],r[dst],delta,strict=True) if d<0])
        data[group]=b
    data["bare"]=dict(cases=len(bare),max_wall=max(x["seconds"] for x in bare),
                      max_commands=max(x["commands"] for x in bare),
                      score=sum(x["score"] for x in bare))
    return data

def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path)
    p.add_argument("work",type=Path)
    p.add_argument("--generate-only",action="store_true")
    a=p.parse_args()
    tools,work=a.tools.resolve(),a.work.resolve()
    rows=generate(tools,work)
    if a.generate_only:return
    r=[];bare=[]
    for i,row in enumerate(rows):
        if row["cohort"]=="bare":
            f=scored(tools,work,row,"bare")
            bare.append(f);save(work/"bare.csv",bare)
            print("BARE",row["seed"],f["score"],f["seconds"],f["commands"],flush=True)
            continue
        v={}
        for j in range(len(ARMS)):
            arm=ARMS[(i+j)%len(ARMS)]
            v[arm]=scored(tools,work,row,arm)
        assert len({e["prefix_signature"] for e in v.values()})==1,v
        assert len({e["base"] for e in v.values()})==1,v
        assert v["fixed"]["energy"]==v["bridge"]["fixed"],v
        r.extend(v[a] for a in ARMS)
        save(work/"results.csv",r)
        print(row["cohort"],row["index"],row["seed"]," ".join(
            f'{a}={v[a]["score"]}/{v[a]["seconds"]}' for a in ARMS),
              "restarts",v["restarts"]["rollouts"],v["bridge"]["rollouts"],
              "fixed_savings",v["fixed"]["savings"],flush=True)
    report=totals(r,bare)
    (work/"summary.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report,indent=2),flush=True)

if __name__=="__main__":
    main()
