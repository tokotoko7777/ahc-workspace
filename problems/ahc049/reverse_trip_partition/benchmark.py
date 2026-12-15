#!/usr/bin/env python3
"""Official plus independent literal per-step durability replay."""
import argparse
import csv
from hashlib import sha256
from pathlib import Path
import re
import subprocess
from time import monotonic

def replay(data,out):
    n,*fields=map(int,data.split())
    W=fields[:n*n];D=fields[n*n:]
    assert len(D)==n*n
    boxes=[i if i else None for i in range(n*n)]
    stack=[]
    pos=(0,0)
    moves=trips=max_stack=0
    limits=[]
    cmd=out.splitlines()
    assert len(cmd)<=2*n*n*n
    vector={b"U":(-1,0),b"D":(1,0),b"L":(0,-1),b"R":(0,1)}
    for i in cmd:
        slot=pos[0]*n+pos[1]
        if i==b"1":
            assert boxes[slot] is not None
            stack.append(boxes[slot])
            boxes[slot]=None
            max_stack=max(max_stack,len(stack))
        elif i==b"2":
            assert boxes[slot] is None and stack
            boxes[slot]=stack.pop()
        else:
            dy,dx=vector[i]
            pos=(pos[0]+dy,pos[1]+dx)
            assert 0<=pos[0]<n and 0<=pos[1]<n
            moves+=1
            load=0
            for j in reversed(stack):
                D[j]-=load
                assert D[j]>0
                load+=W[j]
            if pos==(0,0) and stack:
                limits.extend(D[j] for j in stack)
                stack.clear()
                trips+=1
    assert not stack and all(i is None for i in boxes) and len(limits)==n*n-1
    return n*n+2*n*n*n-moves,moves,trips,max_stack,min(limits),len(cmd)

def main():
    p=argparse.ArgumentParser()
    for k in ("vis","inputs","manifest","out"):
        p.add_argument(k,type=lambda x:Path(x).resolve())
    p.add_argument("arms",nargs="+",help="arm=binary")
    a=p.parse_args()
    arms={k:Path(v).resolve() for k,v in (x.split("=",1) for x in a.arms)}
    a.out.mkdir(parents=True,exist_ok=True)
    common=("file","seed","arm","input_sha","out_sha","score","moves","trips","max_stack","min_margin","commands","wall_s")
    diag=("real_moves","greedy","warm","warm_signature","before_polish","extra_completed","probes",
          "calls","dp_completed","cuts","singles","pairs","savings","labels","transitions","pruned","partition_work","max_union")
    with (a.out/"results.csv").open("w",newline="") as f:
        writer=csv.writer(f);writer.writerow(common+diag)
        for i,case in enumerate(csv.DictReader(a.manifest.open())):
            s=a.inputs/(case["file"]+".txt")
            raw=s.read_bytes()
            phase={}
            names=list(arms)
            for name in names[i%len(names):]+names[:i%len(names)]:
                t=monotonic()
                r=subprocess.run([arms[name]],input=raw,capture_output=True,timeout=2,check=True)
                wall=monotonic()-t
                assert wall<2
                score=replay(raw,r.stdout)
                dest=a.out/(s.stem+"."+name+".txt")
                dest.write_bytes(r.stdout)
                j=subprocess.run([a.vis,s,dest],cwd=a.out,capture_output=True,check=True,timeout=10)
                assert j.stdout.strip()==f"Score = {score[0]}".encode(), (s,name,j.stdout,j.stderr)
                if r.stderr.startswith(b"CARGO "):
                    stats=list(map(int,r.stderr.strip().split()[1:]))
                    assert len(stats)==len(diag) and stats[0]==score[1]
                    assert stats[4]-stats[12]==score[1]
                else:
                    stats=[""]*len(diag)
                    old=re.search(rb"moves=(\d+)",r.stderr)
                    if old: assert int(old[1])==score[1]
                writer.writerow((s.stem,case["seed"],name,sha256(raw).hexdigest(),sha256(r.stdout).hexdigest(),
                                 *score,f"{wall:.7f}",*stats))
                f.flush();phase[name]=(score[1],stats,r.stdout)
            runs=[b[1] for b in phase.values() if b[1][0]!=""]
            assert not runs or all(x[1:4]==runs[0][1:4] for x in runs)
            if "saved" in phase and "warm" in phase:assert phase["saved"][2]==phase["warm"][2]
            print(s.stem,*(f"{k}:{phase[k][0]}" for k in arms),flush=True)
if __name__=="__main__":
    main()
