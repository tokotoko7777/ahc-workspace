#!/usr/bin/env python3
"""Mathematical AHC009 score using integer arithmetic, without float rounding."""
import argparse,csv,hashlib,re
from fractions import Fraction
from pathlib import Path

def score(case: bytes, actions: str) -> int:
    if re.fullmatch(r"[UDLR]{1,200}", actions) is None:
        raise ValueError("expected 1..200 U/D/L/R moves")
    top,*wall=case.decode("ascii").splitlines()
    sy,sx,ty,tx,p=top.split()
    start=int(sy)*20+int(sx);goal=int(ty)*20+int(tx)
    f=Fraction(p); miss=f.numerator; step=f.denominator-miss
    L=range(400)
    nxt={}
    for a,(dy,dx) in zip("UDLR",((-1,0),(1,0),(0,-1),(0,1))):
        z=[]
        for i in L:
            y,x=divmod(i,20); yy,xx=y+dy,x+dx
            if not (0<=yy<20 and 0<=xx<20):
                z.append(i);continue
            blocked=wall[min(y,yy)+20][x]=='1' if dy else wall[y][min(x,xx)]=='1'
            z.append(i if blocked else 20*yy+xx)
        nxt[a]=z
    if start==goal: raise ValueError("expected separate endpoints")
    numer=[0]*400; denominator=1
    for t in range(len(actions)-1,-1,-1):
        n=nxt[actions[t]]; arrival=(400-t)*denominator
        numer=[miss*numer[i]+step*(arrival if j==goal else numer[j]) for i,j in enumerate(n)]
        numer[goal]=0
        denominator*=f.denominator
    return (500000*numer[start]+denominator)//(2*denominator)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("archive",type=Path);p.add_argument("inputs",type=Path)
    args=p.parse_args()
    files={p.stem:p for p in args.inputs.glob("*.txt")}
    total=0;seen=set()
    with args.archive.open(newline="") as f:
        for r in csv.DictReader(f,delimiter="\t"):
            tag=r["case"]
            if tag in seen or tag not in files:raise ValueError("duplicate or unknown input: "+tag)
            seen.add(tag)
            case=files[tag].read_bytes()
            if hashlib.sha256(case).hexdigest()!=r["input_sha256"]:
                raise ValueError("input hash mismatch "+tag)
            if hashlib.sha256(r["actions"].encode("ascii")).hexdigest()!=r["actions_sha256"]:
                raise ValueError("output hash mismatch "+tag)
            s=score(case,r["actions"])
            if s!=int(r["score"]): raise ValueError(f"{tag}: exact {s} differs from archived {r['score']}")
            total+=s
    if seen!=set(files):raise ValueError("incomplete input coverage")
    print(f"{len(seen)} cases: {total:,} exact points")

if __name__=="__main__":main()
