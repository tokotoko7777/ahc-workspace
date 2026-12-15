#!/usr/bin/env python3
"""Fixed official inputs, exact independent skate replay and official visualizer."""
import argparse
import csv
from hashlib import sha256
from pathlib import Path
import re
import subprocess
from time import monotonic

def replay(data,out):
    n,m,*coords=map(int,data.split())
    goals=list(zip(coords[::2],coords[1::2],strict=True))
    assert len(goals)==m
    pos=goals[0]
    nxt=1
    walls=set()
    edits=slides=0
    cuts=[0]
    d={b"U":(-1,0),b"D":(1,0),b"L":(0,-1),b"R":(0,1)}
    lines=out.splitlines()
    assert len(lines)<=2*n*m
    def inside(p):return 0<=p[0]<n and 0<=p[1]<n
    for st,line in enumerate(lines,1):
        op,direction=line.split()
        a,b=d[direction]
        def move(p):return p[0]+a,p[1]+b
        q=move(pos)
        if op==b"A":
            assert inside(q)
            walls.symmetric_difference_update({q})
            edits+=1
            continue
        if op==b"M":
            assert inside(q) and q not in walls
            pos=q
        elif op==b"S":
            slides+=1
            while inside(q) and q not in walls:
                pos=q;q=move(pos)
        else:raise AssertionError(op)
        if nxt<m and goals[nxt]==pos:
            nxt+=1
            cuts.append(st)
    assert nxt==m and len(cuts)==m
    return m+2*n*m-len(lines),len(lines),edits,slides,len(walls),cuts[-1]

def main():
    p=argparse.ArgumentParser()
    for field in ("vis","inputs","manifest","out"):
        p.add_argument(field,type=lambda x:Path(x).resolve())
    p.add_argument("arms",nargs="+",help="name=binary")
    a=p.parse_args()
    arms={k:Path(v).resolve() for k,v in (x.split("=",1) for x in a.arms)}
    a.out.mkdir(parents=True,exist_ok=True)
    fields=("file","seed","input_sha","arm","score","turns","toggles","slides","end_blocks","last_turn",
            "wall_s","output_sha","empty","greedy","warm","checks","old_checks","wide_completed",
            "windows","windows_accepted","expanded","work_cap","time_cap","saved_by_windows")
    with (a.out/"results.csv").open("w",newline="") as csvf:
        w=csv.writer(csvf,lineterminator="\n")
        w.writerow(fields)
        for i,case in enumerate(csv.DictReader(a.manifest.open())):
            src=a.inputs/(case["file"]+".txt")
            raw=src.read_bytes()
            found={}
            names=list(arms)
            for label in names[i%len(names):]+names[:i%len(names)]:
                t=monotonic()
                r=subprocess.run([arms[label]],input=raw,check=True,capture_output=True,timeout=2)
                wall=monotonic()-t
                assert wall<2
                result=replay(raw,r.stdout)
                output=a.out/(src.stem+"."+label+".txt")
                output.write_bytes(r.stdout)
                official=subprocess.run([a.vis,src,output],cwd=a.out,capture_output=True,check=True)
                assert official.stdout.strip()==f"Score = {result[0]}".encode(),official.stdout
                if r.stderr.startswith(b"SK8"):
                    stat=list(map(int,r.stderr.strip().split()[1:]))
                    assert len(stat)==12
                else:
                    stat=[""]*12
                w.writerow((src.stem,case["seed"],sha256(raw).hexdigest(),label,*result,f"{wall:.7f}",
                            sha256(r.stdout).hexdigest(),*stat))
                csvf.flush()
                found[label]=(result[1],stat,r.stdout)
            if "reference" in found and "warm" in found:
                assert found["reference"][2]==found["warm"][2],"warm trace changed"
                assert found["reference"][1][4]==found["warm"][1][3],"same choice count expected"
            stats=[k for _,k,_ in found.values() if k[0]!=""]
            if stats:assert all(k[:3]==stats[0][:3] for k in stats)
            print(src.stem,*(f"{k}:{found[k][0]}" for k in arms),flush=True)

if __name__=="__main__":
    main()
