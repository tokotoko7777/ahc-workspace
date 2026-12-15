#!/usr/bin/env python3
"""Sequential paired solver wall time; official and rational independent scores."""
import csv
from hashlib import sha256
from pathlib import Path
import re
import subprocess
import sys
import time
from independent import replay

metric_names="warm signature trials sweeps sites legal blocked ancestor dots changed topology both earlier revived bypass same grafts restarts gain".split()

def info(data,out):
    n,m,k=map(int,data.splitlines()[0].split())
    lines=[list(map(int,r.split())) for r in out.splitlines()]
    assignment,root=lines[0],lines[1][0]
    boxes=[(i+n,*r) for i,r in enumerate(lines[2:]) if len(r)==3]
    activated={i for i,*_ in boxes}
    g={i:(a,b) for i,t,a,b in boxes}
    reach={root};todo=[root]
    for u in todo:
        for v in g.get(u,()):
            if v not in reach:reach.add(v);todo.append(v)
    h=0xcbf29ce484222325
    for u in [root,*assignment,*[x for r in lines[2:] for x in ((-1,-1,-1) if len(r)==1 else (r[1],r[2],r[0]))]]:
        h=((h^(u+2))*0x100000001b3)&((1<<64)-1)
    shape=(tuple(assignment),root,frozenset(activated))
    return (n,m,k,len(boxes),len(activated&reach),h,shape)

def main():
    vis,inputs,manifest,phase,*arms=sys.argv[1:]
    vis,inputs,manifest,phase=[Path(x).resolve() for x in (vis,inputs,manifest,phase)]
    arms=[(a,Path(x).resolve()) for a,x in (s.split("=",1) for s in arms)]
    phase.mkdir(parents=True,exist_ok=False)
    for tag,_ in arms:(phase/tag).mkdir()
    header="file seed N M K arm input_sha output_sha score reachable_proc installed active elapsed base frozen state_signature".split()+metric_names
    old_pattern=r"^base=(\d+) final=(\d+) frozen=(\d+)$"
    with (phase/"results.csv").open("w",newline="") as fo:
        w=csv.writer(fo);w.writerow(header)
        for j,row in enumerate(csv.DictReader(manifest.open())):
            label,seed=row["file"],row["seed"]
            inp=inputs/(label+".txt")
            data=inp.read_bytes()
            got={}
            r=j%len(arms)
            for arm,prog in arms[r:]+arms[:r]:
                start=time.perf_counter()
                out=subprocess.run([prog],input=data,capture_output=True,check=True,timeout=2.1)
                elapsed=time.perf_counter()-start
                assert elapsed<2.0,(arm,label,elapsed)
                details=out.stderr.decode()
                metrics=re.search(r"^Outlets (.*)$",details,re.M)
                ms=metrics[1].split() if metrics else [""]*len(metric_names)
                old=re.search(old_pattern,details,re.M)
                assert old and len(ms)==len(metric_names), (arm,label,details)
                score,proc=replay(data.splitlines(),out.stdout)
                n,m,k,placed,active,signature,shape=info(data,out.stdout)
                dst=phase/arm/(label+".txt");dst.write_bytes(out.stdout)
                official=subprocess.check_output([vis,inp,dst],cwd=phase,text=True).strip()
                assert f"Score = {score}"==official and int(old[2])==score,(arm,label,official,details,score)
                got[arm]=(label,seed,n,m,k,arm,sha256(data).hexdigest(),sha256(out.stdout).hexdigest(),score,proc,placed,active,f"{elapsed:.8f}",old[1],old[3],signature,*ms),shape
            base=got["incumbent"][0]
            for a,_ in arms:
                record,shape=got[a]
                if record[16]:assert int(record[16])==base[8] and int(record[17])==base[15],(label,a,record[16:18],base[8],base[15])
                if a=="fixed":assert shape==got["incumbent"][1],(label,a,shape)
                w.writerow(record)
            fo.flush()
            print(label,*[f"{a}:{got[a][0][8]}({float(got[a][0][12]):.3f}s)" for a,_ in arms],flush=True)
if __name__=="__main__":main()
