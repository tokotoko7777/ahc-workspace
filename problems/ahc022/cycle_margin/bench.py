#!/usr/bin/env python3
"""Fresh matched AHC022 cohorts, official tester and strict integer replay."""
from pathlib import Path
from hashlib import sha256
from statistics import median
import argparse
import csv
import json
import os
import re
import signal
import subprocess
from time import perf_counter

COHORTS = {
    "dev": [(0, 0, s) for s in (1, 9, 36, 81, 169, 324, 625, 900)],
    "holdout": [(0, 0, s) for s in (1, 4, 16, 25, 49, 64, 100, 144,
                                    196, 225, 289, 400, 484, 576, 729, 900)],
    "stress": [(10, 100, 900), (10, 100, 900), (10, 100, 625),
               (10, 100, 36), (12, 100, 900), (50, 100, 900)],
}
ARMS = ("frozen", "row", "exchange")
COUNTS = ("absolute", "wrong", "placement", "measure_cost", "queries")
EXACT_REPORT = (
    rb"Score = (\d+)\nNumber of wrong answers = (\d+)\n"
    rb"Placement cost = (\d+)\nMeasurement cost = (\d+)\n"
    rb"Measurement count = (\d+)\s*"
)

def digest(x):
    return sha256(x).hexdigest()

def make_cases(tools, work):
    public = tools.parent / "system-seeds.txt"
    assert digest(public.read_bytes()) == (
        "2154215b63e063812cf2bb0ee2370c5193ae4682a3f7ce260e82a52a07663206")
    historical = set(map(int, public.read_text().split()))
    assert len(historical) == 3000
    devs = []
    seeds = set()
    for cohort, shape in COHORTS.items():
        for idx, (l, n, s) in enumerate(shape):
            label = f"dot-ahc022-cycle-rebuild-b1/{cohort}/{idx}"
            seed = int.from_bytes(sha256(label.encode()).digest()[:8], "big")
            assert seed not in seeds and seed not in historical
            seeds.add(seed)
            devs.append((cohort, idx, label, seed, l, n, s))
    assert len(devs) == 30
    (work / "seeds.txt").write_text("".join(
        f"{seed} {l} {n} {s}\n" for _, _, _, seed, l, n, s in devs))
    subprocess.run([tools / "target/release/gen", work / "seeds.txt"],
                   cwd=work, check=True)
    distribution = {digest(p.read_bytes()) for p in (tools / "in").glob("*.txt")}
    assert distribution, "official distributed sample inputs are missing"
    rows, seen = [], set()
    for num, (cohort, idx, label, seed, requested_l, requested_n, s) in enumerate(devs):
        file = f"{num:04d}.txt"
        v = (work / "in" / file).read_bytes()
        d = digest(v)
        assert d not in seen and d not in distribution
        seen.add(d)
        l, n, actual_s = map(int, v.splitlines()[0].split())
        assert s == actual_s and requested_l in (0, l) and requested_n in (0, n)
        rows.append(dict(cohort=cohort, idx=idx, label=label, seed=seed,
                         requested_l=requested_l, requested_n=requested_n,
                         L=l, N=n, S=s, file=file, input_sha256=d))
    csv_write(work / "cases.csv", rows)
    return rows

def validate(case, output):
    v = list(map(int, case.split()))
    l,n,s = v[:3]
    pos = list(zip(v[3:3+2*n:2], v[4:3+2*n:2], strict=True))
    target = v[3+2*n:3+3*n]
    noise = v[3+3*n:]
    assert 10 <= l <= 50 and 60 <= n <= 100 and s in {i*i for i in range(1,31)}
    assert len(noise)==10000 and len(set(pos))==n and sorted(pos)==pos
    assert all(0<=y<l and 0<=x<l for y,x in pos)
    assert sorted(target)==list(range(n))
    lines = [x for x in output.splitlines() if not x.startswith(b"#")]
    grid = [tuple(map(int, x.split())) for x in lines[:l]]
    assert len(grid)==l and all(len(row)==l and all(0<=a<=1000 for a in row) for row in grid)
    cp = sum((grid[y][x]-grid[(y+1)%l][x])**2 + (grid[y][x]-grid[y][(x+1)%l])**2
             for y in range(l) for x in range(l))
    cq=clipped=endpoints=0
    trace=[]
    at=l
    while True:
        i,y,x = map(int,lines[at].split())
        at+=1
        if (i,y,x)==(-1,-1,-1):
            break
        assert len(trace)<10000 and 0<=i<n and -l<y<l and -l<x<l
        a,b=pos[target[i]]
        raw=grid[(a+y)%l][(b+x)%l]+noise[len(trace)]
        z=min(1000,max(0,raw))
        cq+=100*(10+abs(y)+abs(x))
        clipped+=raw!=z
        endpoints+=z in (0,1000)
        trace.append((i,y,x,z))
    assert len(lines)==at+n
    pred=[int(x) for x in lines[at:]]
    assert sorted(pred)==list(range(n))
    w=sum(a!=b for a,b in zip(target,pred,strict=True))
    den=5**w*(cp+cq+10**5)
    val=(10**14*4**w+den-1)//den
    board="".join(" ".join(map(str,row))+"\n" for row in grid).encode()
    return dict(zip(COUNTS,(val,w,cp,cq,len(trace)),strict=True),
                clipped=clipped,endpoints=endpoints,
                board_sha256=digest(board), trace_sha256=digest(repr(trace).encode())), trace

def csv_write(path, rows):
    with path.open("w", newline="") as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator="\n")
        w.writeheader()
        w.writerows(rows)

def official(tools, binary, case):
    start=perf_counter()
    with subprocess.Popen([tools/"target/release/tester", binary],
                          stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,
                          start_new_session=True) as p:
        try:
            out,err=p.communicate(case,timeout=5)
        except BaseException:
            os.killpg(p.pid,signal.SIGKILL)
            p.communicate()
            raise
        elapsed=perf_counter()-start
        assert p.returncode==0 and elapsed<4, (elapsed,err)
    m=re.fullmatch(EXACT_REPORT,err)
    assert m is not None, err
    values, trace=validate(case,out)
    assert tuple(values[k] for k in COUNTS)==tuple(map(int,m.groups()))
    return out,values,trace,elapsed

def expired(*_):
    raise TimeoutError("Independent interactive solver did not finish")

def independent_live(binary, case):
    lines=case.splitlines(keepends=True)
    l,n,_=map(int,lines[0].split())
    pos=[tuple(map(int,line.split())) for line in lines[1:n+1]]
    truth=list(map(int,lines[n+1:2*n+1]))
    noise=list(map(int,lines[2*n+1:]))
    old=signal.signal(signal.SIGALRM,expired)
    t=perf_counter()
    with subprocess.Popen([binary],stdin=subprocess.PIPE,stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE,start_new_session=True) as p:
        signal.setitimer(signal.ITIMER_REAL,4)
        try:
            p.stdin.write(b"".join(lines[:n+1]))
            p.stdin.flush()
            out=[p.stdout.readline() for _ in range(l)]
            grid=[tuple(map(int,line.split())) for line in out]
            assert all(len(row)==l and all(0<=z<=1000 for z in row) for row in grid)
            q=0
            while True:
                line=p.stdout.readline()
                out.append(line)
                i,y,x=map(int,line.split())
                if (i,y,x)==(-1,-1,-1):
                    break
                assert 0<=i<n and -l<y<l and -l<x<l and q<10000
                ay,ax=pos[truth[i]]
                a=min(1000,max(0,grid[(ay+y)%l][(ax+x)%l]+noise[q]))
                p.stdin.write(f"{a}\n".encode())
                p.stdin.flush()
                q+=1
            out.extend(p.stdout.readline() for _ in range(n))
            p.stdin.close()
            assert p.stdout.read()==b"" and p.stderr.read()==b"" and p.wait()==0
        except BaseException:
            if p.poll() is None:
                os.killpg(p.pid,signal.SIGKILL)
            raise
        finally:
            signal.setitimer(signal.ITIMER_REAL,0)
            signal.signal(signal.SIGALRM,old)
    return b"".join(out),perf_counter()-t

def summaries(results):
    report={}
    for cohort in COHORTS:
        r={a:[x for x in results if x["cohort"]==cohort and x["arm"]==a] for a in ARMS}
        report[cohort]={}
        for arm,data in r.items():
            report[cohort][arm]={k:sum(x[k] for x in data) for k in COUNTS}
            report[cohort][arm].update(
                cases=len(data),wrong_cases=sum(x["wrong"]!=0 for x in data),
                query_max=max(x["queries"] for x in data),
                wall_max=max(x["seconds"] for x in data),
                wall_median=median(x["seconds"] for x in data),
                clipped=sum(x["clipped"] for x in data))
        for arm in ("frozen","row"):
            old=r[arm]
            new=r["exchange"]
            diff=[y["absolute"]-x["absolute"] for x,y in zip(old,new,strict=True)]
            report[cohort][f"exchange_vs_{arm}"]={
                "wtl":[sum(x>0 for x in diff),sum(x==0 for x in diff),sum(x<0 for x in diff)],
                "median_absolute_ratio":median(y["absolute"]/x["absolute"]
                                               for x,y in zip(old,new,strict=True)),
                "worse":[{"seed":y["seed"],"S":y["S"],"delta":d,
                          "old_wrong":x["wrong"],"new_wrong":y["wrong"]}
                         for x,y,d in zip(old,new,diff,strict=True) if d<0]}
        report[cohort]["row_cycle_prefix_queries_mean"] = sum(
            x["prefix_row_cycle"] for x in r["row"])/len(r["row"])
    return report

def main():
    p=argparse.ArgumentParser()
    p.add_argument("tools",type=Path)
    p.add_argument("work",type=Path)
    a=p.parse_args()
    tools,work=a.tools.resolve(),a.work.resolve()
    cases=make_cases(tools,work)
    results=[]
    strict=[]
    for ix,r in enumerate(cases):
        case=(work/"in"/r["file"]).read_bytes()
        maps={}
        for j in range(len(ARMS)):
            # Serial, with cyclic order to reduce position bias.
            arm=ARMS[(ix+j)%len(ARMS)]
            out, data, trace, elapsed=official(tools,work/arm,case)
            if arm=="exchange" and r["cohort"]=="stress":
                actual,independent_time=independent_live(work/arm,case)
                assert actual==out and validate(case,actual)[0]==data
                strict.append(dict(cohort=r["cohort"],seed=r["seed"],S=r["S"],
                                   queries=data["queries"],wrong=data["wrong"],
                                   absolute=data["absolute"], board_sha256=data["board_sha256"],
                                   exact_output_sha256=digest(actual),
                                   seconds=round(independent_time,6)))
            maps[arm]=(data,trace,elapsed)
        assert len({item[0]["board_sha256"] for item in maps.values()})==1
        pre=0
        for x,y in zip(maps["row"][1],maps["exchange"][1]):
            if x!=y:
                break
            pre+=1
        warm=r["N"]*(9 if r["S"]>220 else 5)
        assert pre>=warm
        for arm in ARMS:
            data,_,elapsed=maps[arm]
            results.append(dict(cohort=r["cohort"],seed=r["seed"],L=r["L"],
                                N=r["N"],S=r["S"],arm=arm,**data,
                                prefix_row_cycle=pre,seconds=round(elapsed,6)))
        print(r["cohort"],r["idx"],r["L"],r["N"],r["S"]," ".join(
            f'{arm}={maps[arm][0]["absolute"]}/{maps[arm][0]["wrong"]}/{maps[arm][0]["queries"]}'
            for arm in ARMS),flush=True)
        csv_write(work/"results.csv",results)
        if strict:
            csv_write(work/"strict.csv",strict)
    report=summaries(results)
    (work/"summary.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report,indent=2))

if __name__=="__main__":
    main()
