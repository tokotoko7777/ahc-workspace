#!/usr/bin/env python3
"""AHC047: Run official scorer and independent suffix/absorbing-chain evaluator."""
import argparse
import csv
from hashlib import sha256
import math
from pathlib import Path
import subprocess
from time import monotonic
import numpy as np

def data(raw):
    z=raw.decode().split()
    n,m,L=map(int,z[:3])
    words=list(zip(z[3::2],map(int,z[4::2]),strict=True))
    assert len(words)==n and m==12
    return m,L,words

def parse_model(out,m):
    rows=[line.split() for line in out.decode().splitlines()]
    assert len(rows)==m and all(len(z)==m+1 for z in rows)
    label="".join(z[0] for z in rows)
    p=[list(map(int,z[1:])) for z in rows]
    return label,p

def expectation(m,L,words,label,p):
    assert len(label)==m and all("a"<=c<="f" for c in label)
    assert len(p)==m and all(len(r)==m and min(r)>=0 and max(r)<=100 and sum(r)==100 for r in p)
    result=np.zeros(m,dtype=np.float64)
    for pattern,weight in words:
        k=len(pattern)
        if not k:result+=weight;continue
        if k>L:continue
        prefix=[pattern[:i] for i in range(k)]
        pairs=[(u,z) for u,c in enumerate(label) for z,x in enumerate(prefix) if not x or x[-1]==c]
        ids={pe:i for i,pe in enumerate(pairs)}
        absorbing=len(pairs)
        a=np.zeros((absorbing+1,absorbing+1),dtype=np.float64)
        a[absorbing,absorbing]=1.
        for i,(u,z) in enumerate(pairs):
            for v,c in enumerate(label):
                if not p[u][v]:continue
                seq=prefix[z]+c
                if seq.endswith(pattern):j=absorbing
                else:j=ids[v,max(q for q,x in enumerate(prefix) if seq.endswith(x))]
                a[i,j]+=p[u][v]/100.
        init=[absorbing if c==pattern else ids[u,int(c==pattern[0])] for u,c in enumerate(label)]
        b=np.linalg.matrix_power(a,L-1)
        result+=weight*np.clip(b[init,absorbing],0,1)
    return result

def summary(data):
    links=[[v for v,x in enumerate(row) if x] for row in data]
    def flood(start):
        seen={start};q=[start]
        for u in q:
            for v in links[u]:
                if v not in seen:seen.add(v);q.append(v)
        return seen
    all_reach=[flood(u) for u in range(len(data))]
    reps={min(v for v in rv if u in all_reach[v]) for u,rv in enumerate(all_reach)}
    closed=sum(all(v in all_reach[u] and u in all_reach[v] for v in all_reach[u]) for u in reps)
    return len(all_reach[0]),len(reps),closed

def main():
    p=argparse.ArgumentParser()
    for k in ("vis","inputs","manifest","out"):
        p.add_argument(k,type=lambda x:Path(x).resolve())
    p.add_argument("arms",nargs="+",help="name=binary")
    a=p.parse_args()
    arms={k:Path(v).resolve() for k,v in (x.split("=",1) for x in a.arms)}
    a.out.mkdir(parents=True,exist_ok=True)
    field=["file","seed","arm","input_sha256","model_sha256","score","expectation","wall_s"]
    stat=["warm_seal","warm_steps","warm_full","extra_steps","extra_full","peaks","intermediate",
          "inter_new_best","fixed_candidates","candidate_rounded_label_gains","raw_label_changes",
          "fixed_intermediate","warm_score","selected_start","after_fixed_shortlist",
          "diagnostic_score","max_label_delta","max_single_score_error"]
    with (a.out/"results.csv").open("w",newline="") as ff, (a.out/"pool.csv").open("w",newline="") as pp:
        writer=csv.writer(ff);writer.writerow(field+stat)
        pools=csv.writer(pp)
        pools.writerow(["file","seed","origin","model_sha256","reachable_from0","scc","closed",
                        "old_start0","shared_start0","shared_best","best_state","rounded_delta","max_independent_error",
                        *[f"state{i}" for i in range(12)]])
        for k,case in enumerate(csv.DictReader(a.manifest.open())):
            src=a.inputs/(case["file"]+".txt")
            raw=src.read_bytes()
            info=data(raw)
            plan=list(arms)
            reports={}
            for name in plan[k%len(plan):]+plan[:k%len(plan)]:
                t=monotonic()
                run=subprocess.run([arms[name]],input=raw,capture_output=True,timeout=2,check=True)
                wall=monotonic()-t
                assert wall<2
                label,trans=parse_model(run.stdout,info[0])
                score=float(expectation(*info,label,trans)[0])
                point=math.floor(score+.5)
                answer=a.out/(src.stem+"."+name)
                answer.write_bytes(run.stdout)
                j=subprocess.run([a.vis,src,answer],cwd=a.out,capture_output=True,check=True)
                assert j.stdout.strip()==f"Score = {point}".encode(),(j.stdout,j.stderr,score)
                debug=next((s.split()[1:] for s in run.stderr.decode().splitlines() if s.startswith("AHC047 ")),None)
                diag=list(map(int,debug[:16]))+list(map(float,debug[16:])) if debug else [""]*18
                if debug:
                    assert len(diag)==18 and diag[2]==6 and diag[15]==point
                count=0
                for row in run.stderr.decode().splitlines():
                    if not row.startswith("POOL "):continue
                    z=row.split()
                    assert len(z)==160
                    origin=int(z[1]); labels=z[2]; v=list(map(int,z[3:147]))
                    rows=[v[i:i+12] for i in range(0,144,12)]
                    ref=float(z[147])
                    g=np.array(list(map(float,z[148:])))
                    h=expectation(*info,labels,rows)
                    e=max(abs(h-g))
                    assert e<.00004 and abs(ref-g[0])<.00004,(src,origin,e,ref-g[0])
                    pick=int(np.argmax(g))
                    reach,reps,closed=summary(rows)
                    pools.writerow([src.stem,case["seed"],origin,sha256(" ".join(z[2:147]).encode()).hexdigest(),
                                    reach,reps,closed,f"{ref:.12f}",f"{g[0]:.12f}",f"{g[pick]:.12f}",pick,
                                    math.floor(g[pick]+.5)-math.floor(g[0]+.5),f"{e:.12g}",
                                    *[f"{x:.12f}" for x in g]])
                    count+=1
                if name=="starts":assert count==7
                writer.writerow([src.stem,case["seed"],name,sha256(raw).hexdigest(),sha256(run.stdout).hexdigest(),
                                 point,f"{score:.10f}",f"{wall:.7f}",*diag])
                ff.flush();pp.flush()
                reports[name]=(point,diag,run.stdout)
            active=[x for _,x,_ in reports.values() if x[0]!=""]
            if active:assert all(z[:3]==active[0][:3] for z in active),reports
            if "fixed" in reports and "saved" in reports:
                assert reports["fixed"][2]==reports["saved"][2], (src,"frozen old drift")
            print(src.stem,*(f"{name}:{reports[name][0]}" for name in arms),flush=True)

if __name__=="__main__":
    main()
