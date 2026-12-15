#!/usr/bin/env python3
"""Sequential paired measurement, with rotated arm order and independent scorer."""
import csv
import hashlib
import pathlib
import re
import subprocess
import sys
import time

def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def run():
    vis,independent,indir,meta,folder,*arms=sys.argv[1:]
    vis,independent,indir,meta,folder=(pathlib.Path(p).resolve() for p in (vis,independent,indir,meta,folder))
    arms=[(a,pathlib.Path(x).resolve()) for a,x in (raw.split("=",1) for raw in arms)]
    folder.mkdir(parents=True,exist_ok=False)
    for a,_ in arms:(folder/a).mkdir()
    fields="file seed N M arm input_sha output_sha score expected survival25 survival50 survival75 survival90 first_death wall_s ref signature sweeps cut w2 w4 p2 p4 accept2 accept4 escape4 moved34 gain gain4 gain_escape".split()
    with (folder/"results.csv").open("w",newline="") as f:
        out=csv.writer(f);out.writerow(fields)
        for i,row in enumerate(csv.DictReader(meta.open())):
            k=row["file"];inp=indir/(k+".txt");data=inp.read_bytes()
            r={}
            rot=i%len(arms)
            for a,prog in arms[rot:]+arms[:rot]:
                start=time.perf_counter()
                got=subprocess.run([prog],input=data,capture_output=True,check=True,timeout=2.10)
                wall=time.perf_counter()-start
                assert wall<2.0,(k,a,wall)
                dst=folder/a/(k+".txt");dst.write_bytes(got.stdout)
                diag=got.stderr.decode()
                model=re.search(r"^Model = (\d+)$",diag,re.M)
                assert model,(k,a,diag)
                metrics=re.search(r"^Window (.*)$",diag,re.M)
                ms=metrics.group(1).split() if metrics else [""]*15
                assert len(ms)==15, (k,a,ms)
                visout=subprocess.run([vis,inp,dst],cwd=folder,capture_output=True,text=True,check=True,timeout=8).stdout
                official=re.search(r"Score\s*=\s*(\d+)\b",visout)
                other=subprocess.check_output([independent,inp,dst],text=True,timeout=8).strip().split(",")
                assert official and model[1]==official[1]==other[0],(k,a,model[1],visout,other)
                r[a]=[k,row["seed"],row["N"],row["M"],a,sha(inp),sha(dst),*other,f"{wall:.8f}",*ms]
                assert len(r[a])==len(fields)
            for a,_ in arms:out.writerow(r[a])
            f.flush()
            print(k,*[f"{a}:{r[a][7]}({float(r[a][14]):.3f}s)" for a,_ in arms],flush=True)
if __name__=="__main__":run()
