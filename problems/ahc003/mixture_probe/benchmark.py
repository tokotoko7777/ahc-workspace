#!/usr/bin/env python3
import csv, hashlib, json, math, re, subprocess, sys, time
from pathlib import Path

def filehash(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def independent(case, paths):
    tokens=[line.split() for line in case.read_text().splitlines()]
    h=[list(map(int,line)) for line in tokens[:30]]
    v=[list(map(int,line)) for line in tokens[30:59]]
    qs=tokens[59:]
    if len(qs)!=1000 or len(paths)!=1000:
        raise ValueError("not 1000 legal moves")
    score=0.
    for query,path in zip(qs,paths,strict=True):
        r,c,x,y,shortest=map(int,query[:5])
        visited={(r,c)}
        length=0
        for a in path:
            if a=='U' and r>0:
                r-=1;length+=v[r][c]
            elif a=='D' and r<29:
                length+=v[r][c];r+=1
            elif a=='L' and c>0:
                c-=1;length+=h[r][c]
            elif a=='R' and c<29:
                length+=h[r][c];c+=1
            else:
                raise ValueError("invalid/outside movement")
            if (r,c) in visited: raise ValueError("repeated vertex")
            visited.add((r,c))
        if (r,c)!=(x,y) or length<shortest or length<=0:
            raise ValueError("invalid terminal or path distance")
        score=score*.998+shortest/length
    return math.floor(2312311*score+.5)

def one(tester, case, binary):
    # No concurrent solvers; wall time includes the official interactive tester.
    start=time.perf_counter()
    p=subprocess.run([tester,str(case),str(binary)],capture_output=True,text=True,timeout=2.)
    ms=(time.perf_counter()-start)*1e3
    matches=re.findall(r"^Score = (\d+)$",p.stderr,re.M)
    if p.returncode!=0 or len(matches)!=1 or ms>2000:
        raise ValueError(f"bad official execution ({case.name}, {binary.name}): exit={p.returncode}, ms={ms}\n{p.stderr[-1000:]}")
    x=int(matches[0])
    if x!=independent(case,p.stdout.splitlines()) or x==0:
        raise ValueError("independently recomputed score or legality disagrees")
    telemetry=next((json.loads(line) for line in p.stderr.splitlines() if line.startswith("{")), {})
    return x,round(ms,3),telemetry,hashlib.sha256(p.stdout.encode()).hexdigest()

def main():
    out,tester,binaries=Path(sys.argv[1]).resolve(),str(Path(sys.argv[2]).resolve()),Path(sys.argv[3]).resolve()
    sides=("incumbent","fixed","tempered","audit")
    binary={k:binaries/k for k in sides}
    full=[("dev",out/"dev"),("holdout",out/"holdout")]
    tracefields=["scheduled","uncertain","opposed","eligible","would_fixed","would_tempered",
                 "objectives_disagree","override_path","first_divergent_turn","extra_sec","modified_predicted_cost","locked_model","locked_at","cpu_seconds"]
    meta=dict(tester=filehash(Path(tester)),binaries={x:filehash(z) for x,z in binary.items()},inputs={})
    for suite,q in full:
        ids=[int(x) for x in (q/"seeds.txt").read_text().split()]
        for i,x in enumerate(ids):
            p=q/"in"/f"{i:04}.txt"
            meta["inputs"][f"{suite}/{x}"]=filehash(p)
    (out/"manifest.json").write_text(json.dumps(meta,indent=2)+"\n")
    with (out/"scores.csv").open("w",newline="") as f:
        writer=csv.writer(f)
        writer.writerow(["suite","seed","arm","score","official_wall_ms","route_digest",*tracefields])
        for suite,q in full:
            ids=[int(x) for x in (q/"seeds.txt").read_text().split()]
            for i,x in enumerate(ids):
                p=q/"in"/f"{i:04}.txt"
                ret={}
                order=sides if i%2==0 else sides[::-1]
                for lab in order:
                    score,ms,t,digest=ret[lab]=one(tester,p,binary[lab])
                    writer.writerow([suite,x,lab,score,ms,digest,*[t.get(k,"") for k in tracefields]])
                    f.flush()
                if ret["audit"][3]!=ret["incumbent"][3]:
                    raise ValueError("counterfactual audit altered actual route")
                print(suite,x,*[(lab,ret[lab][0]) for lab in sides[:3]],flush=True)
if __name__=="__main__":
    main()
