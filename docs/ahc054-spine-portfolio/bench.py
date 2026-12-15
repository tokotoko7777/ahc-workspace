#!/usr/bin/env python3
from __future__ import annotations
import argparse, csv, hashlib, json, re, statistics, subprocess, time
from pathlib import Path
P=Path(__file__).resolve().parent
SPLITS={"dev":8,"primary":20,"bare":8}
DIAG=("spine","active_turns","opened","branches","offers","conditionings","impossible","mismatch","prob_sum","uniform_sum","static_challengers","simulations","active_ms")
COLUMNS=("split","seed","arm","n","k","score","planted","path","actions","redraws","wall")+DIAG

def seeds(split):
    return [int.from_bytes(hashlib.sha256(f"AHC054/public-action-20261215/v1/{split}/{i}".encode()).digest()[:8],"little") for i in range(SPLITS[split])]

def checked(tester,replay,case,binary,scratch,prefix=(),assert_wall=True):
    data=case.read_bytes()
    begin=time.monotonic_ns()
    run=subprocess.run([*prefix,tester,binary],input=data,capture_output=True,timeout=8,check=True)
    wall=(time.monotonic_ns()-begin)/1e9
    scratch.write_bytes(run.stdout)
    a=subprocess.run([*prefix,replay,case,scratch],capture_output=True,check=True,text=True)
    score,planted,path,actions,redraws=map(int,a.stdout.split())
    m=re.findall(rb"^Score = (\d+)$",run.stderr,re.M)
    assert len(m)==1 and score==int(m[0]) and score>=path>0,(case,binary,run.stderr)
    # A full two seconds including local post-cutoff/final rendering is stronger
    # than the online measurement; error and separate timing are not discarded.
    if assert_wall:assert wall < 2,(case,binary,wall)
    n=int(data.split()[0])
    k=sum(row.count(b"T") for row in data.splitlines()[1:n+1])
    old=re.search(rb"^path=(\d+)$",run.stderr,re.M)
    trace=re.search(rb"^S (.*)$",run.stderr,re.M)
    if old:
        assert int(old[1])==path
        d=[int(old[1])]
    elif trace:
        parts=trace[1].split();assert len(parts)==len(DIAG)
        d=[int(x) if i not in (8,9,12) else float(x) for i,x in enumerate(parts)]
        assert path<=d[0]<=score and d[6]==0 and d[7]==0,(case,binary,d)
        assert d[-1]<2000.
    else:
        d=[]
    return [n,k,score,planted,path,actions,redraws,f"{wall:.8f}"]+d+[""]*(len(DIAG)-len(d))

def main():
    ap=argparse.ArgumentParser()
    for key in ("gen","tester","replay","work","csv"):ap.add_argument(key,type=Path)
    ap.add_argument("split",choices=SPLITS)
    ap.add_argument("arms",nargs="+",help="name:binary")
    args=ap.parse_args()
    work=args.work.resolve();work.mkdir(parents=True,exist_ok=True)
    ss=work/"seeds.txt";items=seeds(args.split);ss.write_text("".join(f"{s}\n" for s in items))
    manifest=work/"seed-manifest.csv"
    arms=[(arm,Path(bin).resolve()) for arm,bin in (x.split(":",1) for x in args.arms)]
    cases=work/"inputs"
    subprocess.run([args.gen.resolve(),ss,"-d",cases],check=True)
    with manifest.open("w") as m,args.csv.open("w",newline="") as o:
        m.write("split,index,seed,input_sha256\n")
        w=csv.writer(o,lineterminator="\n");w.writerow(COLUMNS)
        for i,s in enumerate(items):
            case=cases/f"{i:04}.txt"
            m.write(f"{args.split},{i},{s},{hashlib.sha256(case.read_bytes()).hexdigest()}\n")
            ordered=arms[i%len(arms):]+arms[:i%len(arms)]
            if i%2:ordered.reverse()
            for label,binary in ordered:
                raw=work/f"{i:04}.{label}.out"
                data=checked(args.tester.resolve(),args.replay.resolve(),case,binary,raw)
                w.writerow([args.split,s,label]+data);o.flush()
            print(f"{args.split} {i+1}/{len(items)}",flush=True)

if __name__=="__main__":main()
