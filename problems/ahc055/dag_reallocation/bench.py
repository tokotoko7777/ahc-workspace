#!/usr/bin/env python3
"""Paired tests with the official Rust visualization/scorer and independent replay."""
from __future__ import annotations
import argparse,csv,hashlib,re,statistics,subprocess,time
from pathlib import Path

SPLITS={"dev":8,"primary":20,"bare":8}
DIAG=("warm","proposals","scored","accepted","adjacent","backward","cycle","rebased","repairs","repair_accept","visits","reheats","touched","cut_searches","cut_options","cut_gain")
HEADER=("split","seed","arm","score","attacks","hands","weapon_hits","unlock_depth","early_hands","spent_weapons","order","wall")+DIAG

def seeds(split):
    return [int.from_bytes(hashlib.sha256(f"ahc055/dag-realloc-20261215/v1/{split}/{i}".encode()).digest()[:8],"little") for i in range(SPLITS[split])]

def independently_replay(inp,output):
    n,*data=map(int,inp.split())
    assert len(data)==n*(n+2)
    h=data[:n];durability=data[n:2*n];damage=data[2*n:]
    hsum=sum(h);remaining=durability.copy()
    hands=hits=early=0;depth=[0]*n;order=[]
    for line in output.splitlines():
        w,b=map(int,line.split())
        assert -1<=w<n and 0<=b<n and h[b]>0
        if w==-1:
            h[b]-=1;hands+=1;early+=len(order)<10
        else:
            assert h[w]<=0 and remaining[w]>0
            depth[b]=max(depth[b],depth[w]+1)
            h[b]-=damage[w*n+b];remaining[w]-=1;hits+=1
        if h[b]<=0:order.append(b)
    assert len(order)==n
    digest=hashlib.sha256(bytes(order)).hexdigest()
    return hsum-hands-hits+1,hands+hits,hands,hits,max(depth),early,sum(c>r for c,r in zip(durability,remaining)),digest

def evaluate(exe,vis,case,destination):
    inp=case.read_bytes()
    start=time.perf_counter()
    sol=subprocess.run([exe],input=inp,check=True,capture_output=True,timeout=2.5)
    elapsed=time.perf_counter()-start
    if elapsed>=2:raise TimeoutError(f"{exe} {case.name} {elapsed}s")
    result=independently_replay(inp,sol.stdout)
    destination.write_bytes(sol.stdout)
    val=subprocess.run([vis,case,destination],cwd=destination.parent,check=True,capture_output=True,timeout=12)
    official=re.search(rb"Score = (\d+)",val.stdout+val.stderr)
    score=re.search(rb"^Model = (\d+)\s*$",sol.stderr,re.M)
    trace=re.search(rb"^Diag (.*)$",sol.stderr,re.M)
    assert official and score and int(official[1])==int(score[1])==result[0],(case,exe,sol.stderr,val.stdout)
    d=list(map(int,trace[1].split())) if trace else [""]*len(DIAG)
    if trace and len(d)==13:d.extend([0,0,0])  # early direct-only stage
    assert len(d)==len(DIAG)
    assert not trace or d[0]>=result[1],(case,exe,d,result)
    return [*result,f"{elapsed:.9f}",*d]

def main():
    p=argparse.ArgumentParser()
    for k in ("gen","vis","work","csv"):
        p.add_argument(k,type=lambda a:Path(a).resolve())
    p.add_argument("split",choices=(*SPLITS,"sample"))
    p.add_argument("--seed-list",type=Path)
    p.add_argument("--limit",type=int,default=50)
    p.add_argument("arms",nargs="+",help="name:path/to/binary")
    a=p.parse_intermixed_args();a.work.mkdir(parents=True,exist_ok=True)
    arm=[(name,Path(exe).resolve()) for name,exe in (x.split(":",1) for x in a.arms)]
    if a.split=="sample":
        assert a.seed_list and 1<=a.limit<=100
        ss=[int(x) for x in a.seed_list.read_text().split()][:a.limit]
        assert len(ss)==a.limit and len(set(ss))==a.limit
    else:
        assert not a.seed_list
        ss=seeds(a.split)
    seedfile=a.work/"seeds.txt"
    seedfile.write_text("".join(f"{s}\n" for s in ss))
    dest=a.work/"inputs"
    subprocess.run([a.gen,seedfile,"-d",dest],check=True)
    with a.csv.open("w",newline="") as out,(a.work/"seed-manifest.csv").open("w") as manifest:
        w=csv.writer(out,lineterminator="\n");w.writerow(HEADER)
        manifest.write("split,index,seed,input_sha256\n")
        for i,seed in enumerate(ss):
            case=dest/f"{i:04}.txt"
            manifest.write(f"{a.split},{i},{seed},{hashlib.sha256(case.read_bytes()).hexdigest()}\n")
            rotated=arm[i%len(arm):]+arm[:i%len(arm)]
            if i%2:rotated.reverse()
            warm=[]
            for label,exe in rotated:
                r=evaluate(exe,a.vis,case,a.work/f"{i:04}.{label}.txt")
                if r[9] != "":warm.append(r[9])
                w.writerow((a.split,seed,label,*r));out.flush()
            assert not warm or len(set(warm))==1,(a.split,seed,warm)
            print(f"{a.split} {i+1}/{len(ss)}",flush=True)
if __name__=="__main__":main()
