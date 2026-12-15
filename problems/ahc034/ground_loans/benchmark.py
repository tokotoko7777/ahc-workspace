#!/usr/bin/env python3
"""Pair fixed v4 movement bytes, then compare separate routing arms."""
import argparse
from collections import defaultdict
import csv
import hashlib
import json
from pathlib import Path
import re
from statistics import mean,median
import subprocess
from time import perf_counter

SETS={"dev":8,"fixed":20,"geomdev":6,"geomhold":16,"bare":4,"final":4,"pipeline":12,"production":4}
TAG=("base","model","moves","carry","handling","borrow","peak_debt","service","status","nodes")
PIPETAG=("literal","model","moves","carry","handling","borrow","peak_debt","service","tries","complete","updates","prep_ms","allocation_ms")
GEOTAG=("valid_coverage","past_sign_gate","past_loan_gate","newly_feasible","attempts","flow_runs","flow_complete","flow_wins")
MOVES={b"L":(0,-1),b"R":(0,1),b"U":(-1,0),b"D":(1,0)}

def sha(data):return hashlib.sha256(data).hexdigest()

def csvout(path,rows):
    with path.open("w",newline="") as f:
        w=csv.DictWriter(f,list(dict.fromkeys(k for r in rows for k in r)),lineterminator="\n")
        w.writeheader();w.writerows(rows)

def generate(tool,work):
    old=set(map(int,Path(__file__).with_name("older-seeds.txt").read_text().split()))
    official=set(map(int,(tool/"seeds.txt").read_text().split()))
    assert len(old)>=200 and len(official)==100 and old.isdisjoint(official)
    together=old|official;out=[]
    for g,n in SETS.items():
        for j in range(n):
            label=f"dot-ahc034-ground-loans-b1/{g}/{j}"
            k=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],"big")
            assert k not in together;together.add(k)
            out.append(dict(cohort=g,index=j,seed=k,label=label,file=f"{len(out):04d}.txt"))
    z=work/"seeds.txt";z.write_text("".join(f"{r['seed']}\n" for r in out))
    subprocess.run([tool/"target/release/gen",z],cwd=work,check=True)
    hashes={sha(f.read_bytes()) for f in (tool/"in").glob("*.txt")}
    assert len(hashes)==100
    for r in out:
        h=sha((work/"in"/r["file"]).read_bytes())
        assert h not in hashes;hashes.add(h);r["input_sha256"]=h
    csvout(work/"cases.csv",out);return out

def replay(data,out):
    n,*initial=map(int,data.split())
    assert n==20 and len(initial)==n*n and sum(initial)==0
    h=initial[:];floor=[min(0,v) for v in h];base=sum(map(abs,h))
    r=c=load=steps=carry=handle=borrow=debt=peak=0
    sequence=[]
    for act in out.splitlines():
        if act in MOVES:
            dr,dc=MOVES[act];r+=dr;c+=dc
            assert 0<=r<n and 0<=c<n
            steps+=1;carry+=load;sequence.append(act)
        else:
            assert re.fullmatch(rb"[+-][1-9][0-9]*",act),act
            amount=int(act);assert 0<abs(amount)<=1000000
            pos=r*n+c
            debt_before=max(0,floor[pos]-h[pos])
            h[pos]-=amount;load+=amount;handle+=abs(amount)
            debt_delta=max(0,floor[pos]-h[pos])-debt_before
            debt+=debt_delta;borrow+=max(debt_delta,0);peak=max(peak,debt)
            assert load>=0
    assert not any(h) and load==0
    commands=len(out.splitlines());assert commands<=100000
    cost=steps*100+carry+handle
    score=(2*10**9*base+cost)//(2*cost)
    return dict(cost=cost,score=score,base_handling=base,carry=carry,handling=handle,moves=steps,road=100*steps,
                service=commands-steps,commands=commands,borrow=borrow,peak_debt=peak,
                motion_sha256=sha(b"".join(sequence)),output_sha256=sha(out))

def one(tool,work,row,arm,data,reference=None):
    src=work/"in"/row["file"]
    if arm not in ("prior","bare","final","final_fixed","pipeline0","pipeline2","production"):
        assert reference is not None
        inp=data.rstrip()+b"\n"+str(len(reference.splitlines())).encode()+b"\n"+reference
    else:inp=data
    start=perf_counter()
    a=subprocess.run([work/arm],input=inp,capture_output=True,check=True,timeout=2)
    secs=perf_counter()-start
    assert 0<secs<2,(row,arm,secs)
    z=replay(data,a.stdout)
    path=work/(row["file"]+"."+arm+".out");path.write_bytes(a.stdout)
    b=subprocess.run([tool/"target/release/vis",src,path],cwd=work,capture_output=True,check=True,timeout=10)
    assert b.stdout.strip()==f"Score = {z['score']}".encode(),(row,arm,b.stdout,b.stderr)
    z.update(cohort=row["cohort"],seed=row["seed"],arm=arm,seconds=round(secs,6))
    if arm=="prior":
        b=re.search(rb"move=(\d+) fixed=(\d+) walk=(\d+)",a.stderr)
        assert b and int(b[1])==z["road"]+z["carry"] and int(b[3])==z["moves"] and not z["borrow"]
    elif arm in ("bare","final","final_fixed","production"):
        assert not a.stderr,a.stderr
    elif arm.startswith("pipeline"):
        b=re.fullmatch(rb"PIPE "+rb" ".join([rb"(\d+)"]*len(PIPETAG))+rb"\s*",a.stderr)
        assert b,(row,arm,a.stderr)
        m=dict(zip(PIPETAG,map(int,b.groups()),strict=True))
        assert m["model"]==z["cost"]<=m["literal"]
        assert all(z[k]==m[k] for k in ("moves","carry","handling","borrow","peak_debt","service"))
        z.update(m)
    else:
        tag=TAG+(GEOTAG if arm.startswith("geom") else ())
        b=re.fullmatch(rb"SOIL "+rb" ".join([rb"(\d+)"]*len(tag))+rb"\s*",a.stderr)
        assert b,(row,arm,a.stderr)
        m=dict(zip(tag,map(int,b.groups()),strict=True))
        assert m["model"]==z["cost"]<=m["base"]
        assert all(z[k]==m[k] for k in ("moves","carry","handling","borrow","peak_debt","service"))
        assert m["status"]==1,(row,arm,m)
        assert arm not in ("sign","store") or not z["borrow"]
        z.update(m)
    return z,a.stdout

def pair(left,right):
    pairs=list(zip(left,right,strict=True))
    assert all(x["seed"]==y["seed"] for x,y in pairs)
    cost=[y["cost"]-x["cost"] for x,y in pairs]
    score=[y["score"]-x["score"] for x,y in pairs]
    return dict(cost_delta=sum(cost),score_delta=sum(score),
                cost_percent=sum(cost)/sum(x["cost"] for x,y in pairs),score_percent=sum(score)/sum(x["score"] for x,y in pairs),
                wtl=[sum(d<0 for d in cost),cost.count(0),sum(d>0 for d in cost)],median_cost=median(cost),median_score=median(score),
                worst=max(cost),best=min(cost),
                losses=[dict(seed=y["seed"],cost_from=x["cost"],cost_to=y["cost"],score_from=x["score"],score_to=y["score"],delta=d)
                        for (x,y),d in zip(pairs,cost) if d>0])

def main():
    p=argparse.ArgumentParser()
    p.add_argument("tool",type=Path);p.add_argument("run",type=Path)
    p.add_argument("cohort",choices=["generate",*SETS])
    a=p.parse_args();tool,work=a.tool.resolve(),a.run.resolve()
    if a.cohort=="generate":generate(tool,work);return
    q=work/"cases.csv"
    cases=list(csv.DictReader(q.open())) if q.exists() else generate(tool,work)
    rows=[]
    arms=("prior","pipeline0","pipeline2") if a.cohort=="pipeline" else ("production",) if a.cohort=="production" else ("final_fixed","final") if a.cohort=="final" else ("bare",) if a.cohort=="bare" else (
          ("prior","sign","store","loan") if a.cohort in ("dev","fixed") else ("prior","loan","geom_sign","geom_loan"))
    for i,r in enumerate(w for w in cases if w["cohort"]==a.cohort):
        data=(work/"in"/r["file"]).read_bytes();found={}
        if "prior" in arms:
            found["prior"],ref=one(tool,work,r,"prior",data)
        else:ref=None
        others=[k for k in arms if k!="prior"]
        for j in range(len(others)):
            k=others[(i+j)%len(others)]
            found[k],_=one(tool,work,r,k,data,ref)
        if "prior" in found:
            assert all(found[k]["base"]==found["prior"]["cost"] for k in others if "base" in found[k])
            assert all(found[k]["motion_sha256"]==found["prior"]["motion_sha256"] for k in ("sign","store","loan") if k in found)
        if "sign" in found:
            assert found["sign"]["cost"]==found["prior"]["cost"]
            assert found["loan"]["cost"]<=found["store"]["cost"]<=found["sign"]["cost"]
        if "geom_sign" in found:
            assert found["geom_sign"]["cost"]<=found["loan"]["cost"]
            assert found["geom_loan"]["cost"]<=found["loan"]["cost"]
        rows.extend(found[k] for k in arms);csvout(work/(a.cohort+".csv"),rows)
        print(r["seed"]," ".join(f"{k}={found[k]['cost']}/{found[k]['moves']}/{found[k]['borrow']}/{found[k]['seconds']:.4f}" for k in arms),flush=True)
    by=defaultdict(list)
    for r in rows:by[r["arm"]].append(r)
    summary={}
    for k,r in by.items():
        summary[k]=dict(cases=len(r),max_time=max(x["seconds"] for x in r),median_time=median(x["seconds"] for x in r),
                        loan_cases=sum(x["borrow"]>0 for x in r),max_debt=max(x["peak_debt"] for x in r))
        for f in ("cost","score","moves","road","carry","handling","service","commands","borrow","tries","complete","updates",*GEOTAG):
            summary[k][f]=sum(x.get(f,0) for x in r)
    for x,y in (("prior","sign"),("sign","store"),("sign","loan"),("store","loan"),
                ("loan","geom_sign"),("loan","geom_loan"),("geom_sign","geom_loan"),("final_fixed","final"),("prior","pipeline0"),("prior","pipeline2"),("pipeline0","pipeline2")):
        if x in by and y in by:summary[y+"_vs_"+x]=pair(by[x],by[y])
    (work/(a.cohort+"-summary.json")).write_text(json.dumps(summary,indent=2)+"\n")
    print(json.dumps({k:{a:b for a,b in v.items() if a!="losses"} for k,v in summary.items()},indent=2))
if __name__=="__main__":main()
