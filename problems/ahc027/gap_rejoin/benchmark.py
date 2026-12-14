#!/usr/bin/env python3
"""Solve AHC027 in reproducible serial comparisons and replay literal dirt reset."""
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

SET={"dev":8,"holdout":20,"bare":4}
STATS=("base_num","base_len","base_sig","final_num","sa","shared","steps",
       "rand_accept","old_accept","re_accept","probes","starts","geometry","endpoints",
       "eval","cover_reject","valid","positive","shorten","extra_len","fixed_positive","fallback")


def sha(b):
    return hashlib.sha256(b).hexdigest()


def write(p,rs):
    with p.open("w",newline="") as f:
        w=csv.DictWriter(f,fieldnames=list(dict.fromkeys(k for r in rs for k in r)),lineterminator="\n")
        w.writeheader()
        w.writerows(rs)


def generate(tool,work):
    official_seeds=set(map(int,(tool.parent/"system_seeds.txt").read_text().split()))
    old=set(map(int,Path(__file__).with_name("older-seeds.txt").read_text().split()))
    assert len(old)==66 and len(official_seeds)==2000 and old.isdisjoint(official_seeds)
    official_seeds.update(old)
    rows=[]
    for cohort,count in SET.items():
        for i in range(count):
            label=f"dot-astra027-balanced-gap-rejoin-V1/{cohort}/{i}"
            seed=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],"big")
            assert seed not in official_seeds
            official_seeds.add(seed)
            rows.append(dict(cohort=cohort,index=i,seed=seed,label=label,file=f'{len(rows):04d}.txt'))
    dest=work/"seeds.txt"
    dest.write_text("".join(f'{r["seed"]}\n' for r in rows))
    subprocess.run([tool/"target/release/gen",dest],cwd=work,check=True)
    forbidden={sha(p.read_bytes()) for p in (tool/"in").glob("*.txt")}
    assert len(forbidden)==100
    for row in rows:
        body=(work/"in"/row["file"]).read_bytes()
        inp=sha(body)
        assert inp not in forbidden
        forbidden.add(inp)
        row["input_sha256"]=inp
    write(work/"cases.csv",rows)
    return rows


def replay(source,answer):
    x=source.split()
    n=int(x[0]); h=x[1:n]; v=x[n:2*n]; D=list(map(int,x[2*n:]))
    assert 20<=n<=40 and len(D)==n*n and len(h)==n-1 and len(v)==n
    assert len(answer.split())==1 and re.fullmatch(rb"[UDLR]+",answer.strip())
    path=answer.strip()
    l=len(path)
    assert 0<l<=100000
    i=j=0
    vertices=[0]; visits=[[] for _ in D]; visits[0].append(0)
    for t,c in enumerate(path,1):
        if c==85:
            assert i>0 and h[i-1][j]==48
            i-=1
        elif c==68:
            assert i+1<n and h[i][j]==48
            i+=1
        elif c==76:
            assert j>0 and v[i][j-1]==48
            j-=1
        else:
            assert j+1<n and v[i][j]==48
            j+=1
        u=i*n+j
        vertices.append(u)
        if t<l: visits[u].append(t)
    assert vertices[-1]==0 and all(visits)
    last=[0]*len(D)
    acc=0; num=0
    w=sum(D)
    for t in range(1,2*l):
        z=vertices[t%l]
        acc+=w-(t-last[z])*D[z]
        last[z]=t
        if t>=l:num+=acc
    assert num>0
    weighted_gaps=[]
    for d,ts in zip(D,visits):
        prev=ts[-1]-l
        for t in ts:
            weighted_gaps.append(d*(t-prev)**2)
            prev=t
    weighted_gaps.sort(reverse=True)
    return dict(score=(2*num+l)//(2*l),num=num,period=l,n=n,max_gap_cost=weighted_gaps[0],
                top10_gap_cost=sum(weighted_gaps[:10]),once=sum(len(ts)==1 for ts in visits))


def one(tool,work,row,arm):
    ip=work/"in"/row["file"]
    start=perf_counter()
    x=subprocess.run([work/arm],input=ip.read_bytes(),capture_output=True,timeout=3)
    wall=perf_counter()-start
    assert 0<wall<2 and x.returncode==0,(row,arm,wall,x.stderr.decode()[:300])
    answer=x.stdout
    independently=replay(ip.read_bytes(),answer)
    op=work/(row["file"]+"."+arm+".out")
    op.write_bytes(answer)
    judge=subprocess.run([tool/"target/release/vis",ip,op],capture_output=True,check=True,timeout=6,cwd=work)
    assert re.fullmatch(rb"Score = "+str(independently["score"]).encode()+rb"\s*",judge.stdout),judge.stdout
    data=dict(cohort=row["cohort"],seed=row["seed"],arm=arm,**independently,
              seconds=round(wall,6),output_sha256=sha(answer))
    if arm in ("frozen","bare"):
        assert not x.stderr,x.stderr
    else:
        m=re.fullmatch(rb"AHC027 "+rb" ".join([rb"(-?\d+)"]*len(STATS))+rb"\s*",x.stderr)
        assert m, (arm,x.stderr)
        data.update(zip(STATS,map(int,m.groups()),strict=True))
        assert not data["fallback"] and data["final_num"]==data["num"]
    return data


def paired(old,new):
    assert [r["seed"] for r in old]==[r["seed"] for r in new]
    ds=[a["score"]-b["score"] for a,b in zip(old,new)]
    pct=[100*(b["score"]/a["score"]-1) for a,b in zip(old,new)]
    return dict(point_gain=sum(ds),percent_total=100*(sum(b["score"] for b in new)/sum(a["score"] for a in old)-1),
                mean_case_pct=sum(pct)/len(pct),median_case_pct=median(pct),worst_case_pct=max(pct),
                wtl=[sum(x>0 for x in ds),sum(x==0 for x in ds),sum(x<0 for x in ds)],
                losses=[dict(seed=a["seed"],old=a["score"],new=b["score"],percent=pct[i])
                        for i,(a,b) in enumerate(zip(old,new)) if ds[i]<0])


def summary(rows):
    parts=defaultdict(list)
    for r in rows:parts[r["arm"]].append(r)
    out={}
    for n,arr in parts.items():
        out[n]=dict(cases=len(arr),max_wall=max(x["seconds"] for x in arr),
                    median_wall=median(x["seconds"] for x in arr),max_period=max(x["period"] for x in arr))
        for field in ("score","period","max_gap_cost","top10_gap_cost","once")+STATS[4:]:
            out[n][field]=sum(x.get(field,0) or 0 for x in arr)
    for a,b in (("old","rejoin"),("frozen","old"),("frozen","rejoin"),("fx_old","fx_new"),("base","fx_old"),("base","fx_new")):
        if a in parts and b in parts:
            out[f"{b}_versus_{a}"]=paired(parts[a],parts[b])
    if "old" in parts:
        out["same_prefix_cases"]=sum(a["base_sig"]==b["base_sig"] for a,b in zip(parts["old"],parts["rejoin"]))
    return out


def main():
    p=argparse.ArgumentParser()
    p.add_argument("tool",type=Path)
    p.add_argument("work",type=Path)
    p.add_argument("--part",choices=("dev","holdout","bare","all"),default="all")
    p.add_argument("--generate-only",action="store_true")
    a=p.parse_args();tool=a.tool.resolve();work=a.work.resolve()
    if a.generate_only:
        generate(tool,work)
        return
    if (work/"cases.csv").exists():
        with (work/"cases.csv").open() as f:rows=list(csv.DictReader(f))
    else:rows=generate(tool,work)
    for cohort in SET:
        if a.part not in (cohort,"all"):continue
        rr=[r for r in rows if r["cohort"]==cohort]
        if cohort=="dev":arms=("frozen","old","rejoin","base","fx_old","fx_new")
        elif cohort=="holdout":arms=("frozen","old","rejoin")
        else:arms=("bare",)
        collect=[]
        for i,r in enumerate(rr):
            step={}
            for j in range(len(arms)):
                arm=arms[(i+j)%len(arms)]
                step[arm]=one(tool,work,r,arm)
            if cohort!="bare":
                keep=[z for k,z in step.items() if k!="frozen"]
                key=lambda x:(x["base_num"],x["base_len"],x["base_sig"],x["sa"],x["shared"])
                assert len({key(x) for x in keep})==1,(r,[(k,key(v)) for k,v in step.items() if k!="frozen"])
                n=step["old"]["n"]
                for z in keep:
                    assert z["sa"]==7000-160*(n-20) and z["shared"]==30000-800*(n-20),(r,z)
                assert 1.66<step["old"]["seconds"] and 1.66<step["rejoin"]["seconds"]
                if cohort=="dev":
                    assert step["fx_old"]["steps"]==step["fx_new"]["steps"]==1800
                    assert step["base"]["num"]==step["base"]["base_num"] and step["base"]["period"]==step["base"]["base_len"]
            collect.extend(step[arm] for arm in arms)
            write(work/(cohort+".csv"),collect)
            print(cohort,r["index"],r["seed"]," ".join(f'{arm}={step[arm]["score"]}/{step[arm]["period"]}/{step[arm]["seconds"]}'
                                                       for arm in arms),flush=True)
        out=summary(collect)
        (work/(cohort+"-summary.json")).write_text(json.dumps(out,indent=2)+"\n")
        print(json.dumps(out,indent=2),flush=True)


if __name__=="__main__":
    main()
