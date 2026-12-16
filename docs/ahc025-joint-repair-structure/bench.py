#!/usr/bin/env python3
"""Paired official interactive tests and independent truth replay."""
from hashlib import sha256
from pathlib import Path
from statistics import median
from time import perf_counter
import argparse
import csv
import json
import math
import os
import signal
import re
import subprocess

SHAPES={
    "sparse": ((34,5,75),(60,12,132),(92,6,230),(100,21,207)),
    "middle": ((44,3,190),(58,11,245),(80,8,410),(96,20,560)),
    "large": ((40,3,850),(55,12,850),(80,5,1800),(100,24,3100)),
    "edge": ((100,2,3200),(100,25,3200),(100,25,200),(32,2,64)),
}
ARMS=("frozen","certificate")
STATS=("rank_queries","balance_budget","balance_queries","dummy","old_moves","multi",
       "deadline","stalled","considered","picked","rejected","moves0","moves1","moves2",
       "exact_hits","rank_hits","subsumption_hits")
SYSTEM="8a39261299bef0387172c0e0c4523c49b0cb993efd4f702ec7cf5124cf5b4c55"

def sha(w):
    return sha256(w).hexdigest()

def csv_write(path,rows):
    with path.open("w",newline="") as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator="\n")
        w.writeheader()
        w.writerows(rows)

def cases(tools,work,tag="e1",extra_exclusion=()):
    public=(tools.parent/"system-seeds.txt").read_bytes()
    assert sha(public)==SYSTEM
    used=set(map(int,public.split()))
    assert len(used)==5000
    earlier=set(map(int,Path(__file__).with_name("older-seeds.txt").read_text().split()))
    assert len(earlier)==109
    used |= earlier
    used.update(extra_exclusion)
    seen={sha(p.read_bytes()) for p in (tools/"in").glob("*.txt")}
    assert len(seen)==100
    out=[]
    for group,reps in (("dev",1),("holdout",2),("bare",1)):
        for bucket,shapes in SHAPES.items():
            if (group=="bare") != (bucket=="edge"):
                continue
            for i,(n,d,q) in enumerate(shapes):
                tmp=work/f"gen-{group}-{bucket}-{i}"
                tmp.mkdir(exist_ok=True)
                rows=[]
                for j in range(reps):
                    label=f"dot-ahc025-proof-budget-{tag}/{group}/{bucket}/{i}/{j}"
                    seed=int.from_bytes(sha256(label.encode()).digest()[:8],"big")
                    assert seed not in used
                    used.add(seed)
                    rows.append(dict(cohort=group,bucket=bucket,index=i,rep=j,seed=seed,
                                     N=n,D=d,Q=q,label=label))
                (tmp/"seeds.txt").write_text("".join(f'{r["seed"]}\n' for r in rows))
                subprocess.run([tools/"target/release/gen","seeds.txt","--N",str(n),
                                "--D",str(d),"--Q",str(q)],cwd=tmp,check=True)
                for j,row in enumerate(rows):
                    path=tmp/"in"/f"{j:04d}.txt"
                    data=path.read_bytes()
                    assert tuple(map(int,data.splitlines()[0].split()))==(n,d,q)
                    key=sha(data)
                    assert key not in seen
                    seen.add(key)
                    file=f'{len(out):04d}.txt'
                    (work/"in").mkdir(exist_ok=True)
                    (work/"in"/file).write_bytes(data)
                    out.append(dict(**row,file=file,input_sha256=key))
    csv_write(work/"cases.csv",out)
    return out

def fields(data):
    n,d,q,*weights=list(map(int,data.split()))
    assert len(weights)==n and min(weights)>0
    return n,d,q,weights

def loads(labels,w,d):
    v=[0]*d
    for g,x in zip(labels,w,strict=True):
        v[g]+=x
    return v

def exact_score(t):
    d=len(t)
    scaled=10**4*(d*sum(v*v for v in t)-sum(t)**2)
    rounded=math.isqrt(scaled)//d
    return 1+rounded+int(4*scaled>=d*d*(2*rounded+1)**2)

def parse_query(line,n,w):
    a,b,*ids=list(map(int,line.split()))
    assert min(a,b)>0 and len(ids)==a+b
    assert len(set(ids))==len(ids) and all(0<=i<n for i in ids)
    l=tuple(sorted(ids[:a]));r=tuple(sorted(ids[a:]))
    x,y=sum(w[i] for i in l),sum(w[i] for i in r)
    return min((l,r),(r,l)),b">" if x>y else (b"<" if x<y else b"=")

def replay(data,out,stats=None,strict=False):
    n,d,q,w=fields(data)
    lines=out.splitlines()
    normal=[s for s in lines if not s.startswith(b"#")]
    assert len(normal)==q+1
    final=list(map(int,normal[-1].split()))
    assert len(final)==n and set(final)==set(range(d))
    t=loads(final,w,d)
    result=dict(absolute=exact_score(t),final_squared=sum(x*x for x in t),
                initial=0,initial_squared=0,moves=0,strict_moves=0,uniq_balance=0,
                ordering_sha256="",start_sha256="")
    queries=normal[:q]
    tape=[parse_query(s,n,w) for s in queries]
    if stats is None:
        return result
    assert stats["rank_queries"]+stats["balance_queries"]+stats["dummy"]==q
    assert stats["balance_queries"]+stats["dummy"]==stats["balance_budget"]
    r=stats["rank_queries"]
    result.update(ordering_sha256=sha(b"\n".join(queries[:r])),
                  uniq_balance=len({x for x,_ in tape[r:r+stats["balance_queries"]]}))
    at=0; labels=None; ssum=None
    for line in lines:
        if not line.startswith(b"#"):
            at+=1
        elif line.startswith(b"#initial "):
            assert at==r and labels is None
            labels=list(map(int,line.split()[1:]))
            assert len(labels)==n and set(labels)==set(range(d))
            ssum=loads(labels,w,d)
            result.update(initial=exact_score(ssum),initial_squared=sum(x*x for x in ssum),
                          start_sha256=sha(line))
        elif line.startswith(b"#m "):
            assert labels is not None and r<=at<=q-stats["dummy"]
            a,b,sx,sy,*ids=map(int,line.split()[1:])
            assert len(set(ids))==len(ids)==sx+sy and 0<=a<d and 0<=b<d and a!=b
            x,y=ids[:sx],ids[sx:]
            assert all(0<=i<n and labels[i]==a for i in x)
            assert all(0<=i<n and labels[i]==b for i in y)
            diff=sum(w[i] for i in x)-sum(w[i] for i in y)
            before=ssum[a]**2+ssum[b]**2
            ssum[a]-=diff
            ssum[b]+=diff
            gain=before-ssum[a]**2-ssum[b]**2
            assert gain>0 if strict else gain>=0
            assert min(ssum[a],ssum[b])>0
            for i in x:labels[i]=b
            for i in y:labels[i]=a
            result["moves"]+=1
            result["strict_moves"]+=gain>0
        else:
            raise AssertionError(line)
    assert labels==final and ssum==t
    assert result["moves"]==stats["old_moves"]+stats["moves0"]+stats["moves1"]+stats["moves2"]
    return result

def official(tools,binary,data):
    t=perf_counter()
    with subprocess.Popen([tools/"target/release/tester",binary],stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE,stderr=subprocess.PIPE,start_new_session=True) as p:
        try:
            out,err=p.communicate(data,timeout=3)
        except BaseException:
            os.killpg(p.pid,signal.SIGKILL)
            p.communicate()
            raise
    elapsed=perf_counter()-t
    assert p.returncode==0 and elapsed<2,(elapsed,err)
    return out,err,elapsed

def alarm(*_):
    raise TimeoutError("independent interactive time limit")

def independent_live(binary,data):
    n,d,q,w=fields(data)
    t=perf_counter()
    old=signal.signal(signal.SIGALRM,alarm)
    with subprocess.Popen([binary],stdin=subprocess.PIPE,stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE,start_new_session=True) as p:
        signal.setitimer(signal.ITIMER_REAL,2)
        try:
            p.stdin.write(f"{n} {d} {q}\n".encode())
            p.stdin.flush()
            lines=[]
            for _ in range(q):
                line=p.stdout.readline()
                lines.append(line)
                _,answer=parse_query(line,n,w)
                p.stdin.write(answer+b"\n")
                p.stdin.flush()
            lines.append(p.stdout.readline())
            p.stdin.close()
            assert not p.stdout.read() and not p.stderr.read() and p.wait()==0
        except BaseException:
            if p.poll() is None:
                os.killpg(p.pid,signal.SIGKILL)
            raise
        finally:
            signal.setitimer(signal.ITIMER_REAL,0)
            signal.signal(signal.SIGALRM,old)
    return b"".join(lines),perf_counter()-t

def scored(tools,work,case,arm):
    src=(work/"in"/case["file"]).read_bytes()
    out,err,dt=official(tools,work/arm,src)
    diag=None
    if arm!="bare":
        pattern=rb"CERT "+rb" ".join([rb"(\d+)"]*len(STATS))+rb"\n"
        match=re.search(pattern,err)
        assert match,err
        diag=dict(zip(STATS,map(int,match.groups()),strict=True))
        err=err[:match.start()]+err[match.end():]
    replayed=replay(src,out,diag,arm=="certificate")
    m=re.fullmatch(rb"Score = (\d+)\s*",err)
    assert m and int(m.group(1))==replayed["absolute"],(err,replayed)
    row=dict(cohort=case["cohort"],bucket=case["bucket"],seed=case["seed"],
             N=case["N"],D=case["D"],Q=case["Q"],arm=arm,seconds=round(dt,6),
             output_sha256=sha(out),**replayed)
    if arm=="bare":
        independent,wall=independent_live(work/arm,src)
        independent_score=replay(src,independent)["absolute"]
        row.update(independent_seconds=round(wall,6),independent_score=independent_score,
                   exact_live_match=int(out==independent))
    else:
        row.update(diag)
    return row

def summary(results,bare):
    rep={}
    for group in ("dev","holdout"):
        rep[group]={}
        for bucket in ("all","sparse","middle","large"):
            arm={a:[x for x in results if x["cohort"]==group and x["arm"]==a
                    and bucket in ("all",x["bucket"])] for a in ARMS}
            out={}
            for a,r in arm.items():
                out[a]=dict(cases=len(r),absolute=sum(x["absolute"] for x in r),
                            initial=sum(x["initial"] for x in r),
                            max_seconds=max(x["seconds"] for x in r),
                            median_seconds=median(x["seconds"] for x in r))
                for k in ("Q","rank_queries","balance_budget","balance_queries","dummy","moves",
                          "strict_moves","multi","moves0","moves1","moves2","deadline","stalled","rejected"):
                    out[a][k]=sum(x[k] for x in r)
            old,new=(arm[k] for k in ARMS)
            diff=[y["absolute"]-x["absolute"] for x,y in zip(old,new,strict=True)]
            if "pruned_candidates" in STATS:
                for a,k in arm.items():
                    out[a]["pruned_candidates"]=sum(z["pruned_candidates"] for z in k)
            out["wtl"]=[sum(x<0 for x in diff),sum(x==0 for x in diff),sum(x>0 for x in diff)]
            out["median_ratio"]=median(y["absolute"]/x["absolute"] for x,y in zip(old,new,strict=True))
            out["worst_ratio"]=max(y["absolute"]/x["absolute"] for x,y in zip(old,new,strict=True))
            out["losses"]=[dict(seed=y["seed"],N=y["N"],D=y["D"],Q=y["Q"],
                                old=x["absolute"],new=y["absolute"],change=d,
                                old_moves=x["moves"],new_moves=y["moves"])
                           for x,y,d in zip(old,new,diff,strict=True) if d>0]
            rep[group][bucket]=out
    rep["bare"]=dict(cases=len(bare),maximum_official=max(x["seconds"] for x in bare),
                     maximum_independent=max(x["independent_seconds"] for x in bare),
                     byte_matches=sum(x["exact_live_match"] for x in bare))
    return rep

def main():
    global ARMS,STATS
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path)
    p.add_argument("work",type=Path)
    p.add_argument("--dominance",action="store_true")
    p.add_argument("--exclude-cases",type=Path)
    a=p.parse_args()
    tools,work=a.tools.resolve(),a.work.resolve()
    prior=[]
    if a.exclude_cases:
        with a.exclude_cases.open() as f:
            prior=list(csv.DictReader(f))
    if a.dominance:
        assert prior, "use the independent V2 cohort, excluding every V1 seed"
        ARMS=("frozen","pruned")
        STATS+=("pruned_candidates",)
    inputs=cases(tools,work,tag="e2" if a.dominance else "e1",
                 extra_exclusion=[int(r["seed"]) for r in prior])
    assert {r["input_sha256"] for r in inputs}.isdisjoint(r["input_sha256"] for r in prior)
    results=[];bare=[]
    for i,c in enumerate(inputs):
        if c["cohort"]=="bare":
            row=scored(tools,work,c,"bare")
            bare.append(row);csv_write(work/"bare.csv",bare)
            print("BARE",row["N"],row["D"],row["Q"],row["absolute"],
                  row["seconds"],row["independent_seconds"],row["exact_live_match"],flush=True)
            continue
        matched={}
        for a in ARMS[::1 if i%2==0 else -1]:
            matched[a]=scored(tools,work,c,a)
        old,new=(matched[a] for a in ARMS)
        for k in ("initial","initial_squared","ordering_sha256","start_sha256",
                  "rank_queries","balance_budget"):
            assert old[k]==new[k],(k,old,new)
        results.extend((old,new));csv_write(work/"results.csv",results)
        print(c["cohort"],c["bucket"],c["N"],c["D"],c["Q"],old["absolute"],new["absolute"],
              "moves",old["moves"],new["moves"],"multi",new["multi"],
              "realqueries",old["balance_queries"],new["balance_queries"],
              "secs",old["seconds"],new["seconds"],flush=True)
    r=summary(results,bare)
    (work/"summary.json").write_text(json.dumps(r,indent=2)+"\n")
    for k,v in r.items():
        if k=="bare":print(k,v,flush=True)
        else:print(k,{b:(t["frozen"]["absolute"],t[ARMS[1]]["absolute"],t["wtl"])
                      for b,t in v.items()},flush=True)

if __name__=="__main__":
    main()
