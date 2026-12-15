#!/usr/bin/env python3
from __future__ import annotations
import argparse,csv,hashlib,re,subprocess,time
from pathlib import Path

SPLITS={"dev":8,"primary":20,"bare":8}
EXTRA=("warm","fixed","anchor_time","integer_times","delta_terms","coord_tries","block_tries",
       "changed_times","changed_blocks","nearest_endpoints","new_group_plans","boundary_tries","boundary_takes","time_restarts","rotations","restart_takes","rotation_takes")
HEADER=("split","seed","arm","cost","score","event_times","group_digest","seconds")+EXTRA

def seeds(split):
    return [int.from_bytes(hashlib.sha256(f"ahc057/merge-time-blocks-20261215/v1/{split}/{i}".encode()).digest()[:8],"little")
            for i in range(SPLITS[split])]

def evaluate(vis,replay,exe,inp,out):
    beg=time.perf_counter()
    p=subprocess.run([exe],input=inp.read_bytes(),capture_output=True,check=True,timeout=2.7)
    wall=time.perf_counter()-beg
    assert wall<2,(inp,exe,wall)
    out.write_bytes(p.stdout)
    v=subprocess.run([vis,inp,out],cwd=out.parent,capture_output=True,check=True,timeout=8)
    r=subprocess.run([replay,inp,out],capture_output=True,check=True,text=True,timeout=8)
    result=list(map(int,r.stdout.split()))
    assert len(result)==4
    expected=re.search(rb"Score = (\d+)",v.stdout+v.stderr)
    internal=re.search(rb"^Cost = (\d+)$",p.stderr,re.M)
    trace=re.search(rb"^Info (.*)$",p.stderr,re.M)
    assert expected and internal and int(expected[1])==result[1] and int(internal[1])==result[0],(inp,exe,result,p.stderr,v.stdout)
    d=list(map(int,trace[1].split())) if trace else [""]*len(EXTRA)
    assert len(d)==len(EXTRA)
    if trace:assert d[0]>=d[1]>=result[0]
    return result+[f"{wall:.9f}"]+d

def main():
    parser=argparse.ArgumentParser()
    for s in ("gen","vis","replay","work","csv"):parser.add_argument(s,type=lambda x:Path(x).resolve())
    parser.add_argument("split",choices=(*SPLITS,"sample"))
    parser.add_argument("arm",nargs="+")
    parser.add_argument("--seed-list",type=Path)
    parser.add_argument("--limit",type=int,default=50)
    a=parser.parse_intermixed_args();a.work.mkdir(parents=True,exist_ok=True)
    if a.split=="sample":
        assert a.seed_list and 1<=a.limit<=100
        ids=list(map(int,a.seed_list.read_text().split()))[:a.limit]
    else:ids=seeds(a.split)
    sf=a.work/"seeds.txt";sf.write_text("".join(f"{s}\n" for s in ids))
    dat=a.work/"inputs"
    subprocess.run([a.gen,sf,"-d",dat],check=True)
    arms=[(name,Path(exe).resolve()) for name,exe in (item.split(":",1) for item in a.arm)]
    with a.csv.open("w",newline="") as f,(a.work/"seed-manifest.csv").open("w") as mf:
        w=csv.writer(f,lineterminator="\n");w.writerow(HEADER)
        mf.write("split,index,seed,input_sha256\n")
        for i,seed in enumerate(ids):
            inp=dat/f"{i:04}.txt"
            mf.write(f"{a.split},{i},{seed},{hashlib.sha256(inp.read_bytes()).hexdigest()}\n")
            waiting=arms[i%len(arms):]+arms[:i%len(arms)];warm=set();fixed=set();prior=None
            if i%2:waiting.reverse()
            for name,exe in waiting:
                z=evaluate(a.vis,a.replay,exe,inp,a.work/f"{i:04}.{name}.out")
                if z[5]!="":warm.add(z[5])
                if name=="prior":prior=(z[0],z[3])
                if name in ("retime","coords","perturb","rotate"):fixed.add(z[3])
                w.writerow((a.split,seed,name,*z));f.flush()
            assert len(warm)<=1
            if prior and warm:assert prior[0]==next(iter(warm)),(a.split,i,prior,warm)
            if prior and fixed:assert fixed=={prior[1]},(a.split,i,prior,fixed)
            print(f"{a.split} {i+1}/{len(ids)}",flush=True)
if __name__=="__main__":main()
