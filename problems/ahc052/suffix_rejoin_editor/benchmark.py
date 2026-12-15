#!/usr/bin/env python3
"""Sequential matched test, verifying all output with two independent replays."""
import csv
from hashlib import sha256
from pathlib import Path
import re
import subprocess
import sys
import time
from independent import score

def fingerprint(out):
    lines=out.splitlines()
    h=0xcbf29ce484222325
    for line in lines[:10]:
        for c in line.split():
            h=((h^(b'UDLRS'.find(c)+1))*0x100000001b3)&((1<<64)-1)
    for a in lines[10:]:
        h=((h^(int(a)+1))*0x100000001b3)&((1<<64)-1)
    return h

metrics="legacy warm signature warm_passes restarts candidates shortsteps fullsuffix dirty accepted deletes repaired repairs_offered complete_improved max_missing".split()

def run():
    vis,inp,meta,folder,*config=sys.argv[1:]
    vis,inp,meta,folder=[Path(x).resolve() for x in (vis,inp,meta,folder)]
    arms=[(a,Path(f).resolve()) for a,f in (x.split("=",1) for x in config)]
    folder.mkdir(parents=True,exist_ok=False)
    for a,_ in arms:(folder/a).mkdir()
    header="file seed arm input_sha output_sha score turns covered wall_s state_signature".split()+metrics
    with (folder/"results.csv").open("w",newline="") as f:
        w=csv.writer(f);w.writerow(header)
        for i,row in enumerate(csv.DictReader(meta.open())):
            label,seed=row["file"],row["seed"]
            case=inp/(label+".txt");data=case.read_bytes()
            got={}
            r=i%len(arms)
            for a,exe in arms[r:]+arms[:r]:
                now=time.perf_counter()
                proc=subprocess.run([exe],input=data,capture_output=True,check=True,timeout=2.1)
                elapsed=time.perf_counter()-now
                assert elapsed<2.,(a,label,elapsed)
                demo=score(data,proc.stdout);diag=proc.stderr.decode()
                model=re.search(r"^Model = (\d+)$",diag,re.M)
                details=re.search(r"^Trace (.*)$",diag,re.M)
                ds=details[1].split() if details else [""]*len(metrics)
                dst=folder/a/(label+".txt");dst.write_bytes(proc.stdout)
                official=subprocess.run([vis,case,dst],cwd=folder,capture_output=True,check=True,timeout=10)
                value=re.search(rb"Score = (\d+)",official.stdout+official.stderr)
                assert demo["complete"] and model and value and demo["score"]==int(model[1])==int(value[1]),(a,label,demo,diag,official.stdout)
                assert len(ds)==len(metrics),(a,label,diag)
                got[a]=[label,seed,a,sha256(data).hexdigest(),sha256(proc.stdout).hexdigest(),demo["score"],demo["turns"],demo["covered"],f"{elapsed:.8f}",fingerprint(proc.stdout),*ds]
            base=got.get("incumbent")
            for a,_ in arms:
                g=got[a]
                if g[10] and base:
                    assert int(g[11])==base[6] and int(g[12])==base[9] and int(g[13])==20,(label,a,g[10:14],base)
                    if "legacy" in got:assert int(g[10])==got["legacy"][6],(label,a,g[10],got["legacy"][6])
                w.writerow(g)
            f.flush()
            print(label,*[f"{a}:{got[a][6]}({float(got[a][8]):.3f}s)" for a,_ in arms],flush=True)
if __name__=="__main__":run()
