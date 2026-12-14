#!/usr/bin/env python3
"""Official score and an independent union-find topology replay."""
from hashlib import sha256
from pathlib import Path
from statistics import median
from time import perf_counter
import argparse
import csv
import json
import re
import subprocess

COHORT={"dev":8,"holdout":20,"bare":4}
ARMS=("archive","restarts","frontier")
STATS=("prefix_score","prefinish","prefix_starts","prefix_signature","first_carves",
       "extra_starts","extra_roots","fallback","proposals","heat_skips","ring","bfs",
       "shrink","slide","grow","accepted","unchanged","vanish","detached","forbidden","rare","disconnect")

def sha(b):
    return sha256(b).hexdigest()

def save(path,rows):
    with path.open("w",newline="") as f:
        c=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator="\n")
        c.writeheader()
        c.writerows(rows)

def make_cases(tools,work):
    used=set(map(int,Path(__file__).with_name("older-seeds.txt").read_text().split()))
    assert len(used)==96
    rows=[]
    for group,count in COHORT.items():
        for number in range(count):
            label=f"dot-ahc024-frontier-d1/{group}/{number}"
            seed=int.from_bytes(sha256(label.encode()).digest()[:8],"big")
            assert seed not in used
            used.add(seed)
            rows.append(dict(cohort=group,number=number,seed=seed,
                             label=label,input_file=f"{len(rows):04d}.txt"))
    (work/"seeds.txt").write_text("".join(f'{r["seed"]}\n' for r in rows))
    subprocess.run([tools/"target/release/gen",work/"seeds.txt"],cwd=work,check=True)
    digests={sha(p.read_bytes()) for p in (tools/"in").glob("*.txt")}
    assert len(digests)==100
    for r in rows:
        d=sha((work/"in"/r["input_file"]).read_bytes())
        assert d not in digests
        digests.add(d)
        r["input_sha256"]=d
    save(work/"cases.csv",rows)
    return rows

def topology(n,m,tiles):
    assert len(tiles)==n*n and all(0<=c<=m for c in tiles)
    size=n*n
    parent=list(range(size+1))
    def root(x):
        while x!=parent[x]:
            parent[x]=parent[parent[x]]
            x=parent[x]
        return x
    def join(a,b):
        parent[root(a)]=root(b)
    labels=set()
    for i,c in enumerate(tiles):
        y,x=divmod(i,n)
        for j in (i+n if y+1<n else size, i+1 if x+1<n else size,
                  size if y==0 else -1,size if x==0 else -1):
            if j<0:continue
            q=tiles[j] if j<size else 0
            if q==c:
                join(i,j)
            else:
                labels.add((min(c,q),max(c,q)))
    comp={0:root(size)}
    for i,c in enumerate(tiles):
        r=root(i)
        assert comp.setdefault(c,r)==r,("disconnected",c,i)
    assert set(comp)==set(range(m+1)),("missing",set(range(m+1))-set(comp))
    return labels

def verify(data,out):
    n,m,*old=list(map(int,data.split()))
    rows=out.splitlines()
    assert len(rows)==n
    new=[]
    for row in rows:
        v=list(map(int,row.split()))
        assert len(v)==n
        new.extend(v)
    old_t=topology(n,m,old); new_t=topology(n,m,new)
    assert old_t==new_t
    return 1+new.count(0),len(new_t)

def run(tools,work,row,arm):
    inp=work/"in"/row["input_file"]
    data=inp.read_bytes()
    t=perf_counter()
    p=subprocess.run([work/arm],input=data,capture_output=True,timeout=3)
    sec=perf_counter()-t
    assert p.returncode==0 and sec<2,(arm,row,sec,p.stderr)
    score,edges=verify(data,p.stdout)
    out=work/(row["input_file"]+"."+arm+".out")
    out.write_bytes(p.stdout)
    q=subprocess.run([tools/"target/release/vis",inp,out],cwd=work,
                     check=True,timeout=5,capture_output=True)
    assert re.fullmatch(rb"Score = "+str(score).encode()+rb"\s*",q.stdout),q.stdout
    r=dict(cohort=row["cohort"],seed=row["seed"],arm=arm,score=score,
           permanent_contact_pairs=edges,seconds=round(sec,6),output_sha256=sha(p.stdout))
    if arm=="bare":
        assert not p.stderr
    else:
        m=re.fullmatch(rb"FRONTIER "+rb" ".join([rb"(\d+)"]*len(STATS))+rb"\s*",p.stderr)
        assert m is not None,p.stderr
        r.update(zip(STATS,map(int,m.groups()),strict=True))
        assert r["prefinish"]>=r["prefix_score"] and score>=r["prefinish"] and not r["fallback"],r
        if arm=="frontier":
            assert r["accepted"]==r["slide"]+r["grow"]+r["shrink"]
            assert r["proposals"]==sum(r[f] for f in STATS[-7:])+r["heat_skips"]
    return r

def summary(rows,smoke):
    out={}
    for group in ("dev","holdout"):
        r={a:[x for x in rows if x["cohort"]==group and x["arm"]==a] for a in ARMS}
        d={}
        for a,w in r.items():
            d[a]={"cases":len(w),"score":sum(x["score"] for x in w),
                  "avg":sum(x["score"] for x in w)/len(w),
                  "max_wall":max(x["seconds"] for x in w),
                  "median_wall":median(x["seconds"] for x in w),
                  "mean_colored":2501-sum(x["score"] for x in w)/len(w),
                  "mean_extra_starts":sum(x["extra_starts"] for x in w)/len(w),
                  "min_extra_starts":min(x["extra_starts"] for x in w),
                  "max_extra_starts":max(x["extra_starts"] for x in w),
                  "fallback":sum(x["fallback"] for x in w)}
            d[a].update({k:sum(x[k] for x in w) for k in STATS[8:]})
        for a in ("archive","restarts"):
            diff=[y["score"]-x["score"] for x,y in zip(r[a],r["frontier"],strict=True)]
            d[f"frontier_vs_{a}"]={
               "wtl":[sum(x>0 for x in diff),sum(x==0 for x in diff),sum(x<0 for x in diff)],
               "sum_change":sum(diff),"median_change":median(diff),"min_change":min(diff),"max_change":max(diff),
               "worst_seed":r["frontier"][diff.index(min(diff))]["seed"],
               "losses":[{"seed":y["seed"],"change":z,"prefix":y["prefix_score"],
                          "old":x["score"],"new":y["score"]}
                         for x,y,z in zip(r[a],r["frontier"],diff,strict=True) if z<0]}
        envelope=[max(x["score"],y["score"]) for x,y in zip(r["archive"],r["restarts"],strict=True)]
        diff=[x["score"]-bound for x,bound in zip(r["frontier"],envelope,strict=True)]
        d["frontier_vs_best_control"]={"best_aggregate":sum(envelope),
            "wtl":[sum(x>0 for x in diff),sum(x==0 for x in diff),sum(x<0 for x in diff)],
            "sum_change":sum(diff),"median_change":median(diff),"min_change":min(diff),
            "max_change":max(diff)}
        out[group]=d
    out["bare"]={"count":len(smoke),"max_wall":max(x["seconds"] for x in smoke),
                 "sum_score":sum(x["score"] for x in smoke)}
    return out

def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path)
    p.add_argument("work",type=Path)
    p.add_argument("--generate-only",action="store_true")
    a=p.parse_args()
    tools,work=a.tools.resolve(),a.work.resolve()
    cases=make_cases(tools,work)
    if a.generate_only:return
    results=[];smoke=[]
    for i,row in enumerate(cases):
        if row["cohort"]=="bare":
            r=run(tools,work,row,"bare")
            smoke.append(r);save(work/"bare.csv",smoke)
            print("BARE",row["seed"],r["score"],r["seconds"],flush=True)
            continue
        r={}
        for j in range(3):
            a=ARMS[(i+j)%3]
            r[a]=run(tools,work,row,a)
        timed=(r["restarts"],r["frontier"])
        assert all(x["prefix_starts"]==4 for x in timed), r
        assert len({x["prefix_signature"] for x in timed})==1,r
        assert len({x["prefix_score"] for x in timed})==1,r
        results.extend(r[a] for a in ARMS)
        save(work/"results.csv",results)
        print(row["cohort"],row["number"],row["seed"],
              " ".join(f"{a}={r[a]['score']}/{r[a]['seconds']}" for a in ARMS),
              "extra",r["restarts"]["extra_starts"],"slides",r["frontier"]["slide"],flush=True)
    d=summary(results,smoke)
    (work/"summary.json").write_text(json.dumps(d,indent=2)+"\n")
    print(json.dumps(d,indent=2),flush=True)

if __name__=="__main__":
    main()
