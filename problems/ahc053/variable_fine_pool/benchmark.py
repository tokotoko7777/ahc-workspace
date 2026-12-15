#!/usr/bin/env python3
"""Official interaction, independent integer replay and sealed-deck comparison."""
import csv
import hashlib
import math
from pathlib import Path
import re
import subprocess
import sys
import time

metrics="old warm warm_sig used n0 n1 n2 n3 n4 pairs swaps variable_tests variable grow shrink climb kicks resets peak".split()

def replay(data, output):
    n,m,l,u,*desired=map(int,data.split())
    assert n==500 and m==50 and len(desired)==m and all(l<=x<=u for x in desired)
    rows=output.splitlines()
    assert len(rows)==2
    cards,assign=(tuple(map(int,r.split())) for r in rows)
    assert len(cards)==len(assign)==n
    assert all(1<=x<=u for x in cards) and all(0<=g<=m for g in assign)
    acc=[0]*(m+1)
    cnt=[0]*(m+1)
    for p,(v,j) in enumerate(zip(cards,assign,strict=True)):
        acc[j]+=v
        if p>=360:cnt[j]+=1
    residual=[abs(x-y) for x,y in zip(desired,acc[1:],strict=True)]
    error=sum(residual)
    score=math.floor((20-math.log10(1+error))*5e7+.5)
    h=0xcbf29ce484222325
    for k in assign[360:]: h=((h^k)*0x100000001b3)&((1<<64)-1)
    return score,error,max(residual),cards,assign,h,cnt

def sha(b):return hashlib.sha256(b).hexdigest()

def main():
    tester,ind,listfile,folder,*args=sys.argv[1:]
    tester,ind,listfile,folder=[Path(a).resolve() for a in (tester,ind,listfile,folder)]
    arms=[(a,Path(f).resolve()) for a,f in (x.split("=",1) for x in args)]
    folder.mkdir(parents=True,exist_ok=False)
    for a,_ in arms:(folder/a).mkdir()
    known_deck=None
    with (folder/"results.csv").open("w",newline="") as out:
        w=csv.writer(out)
        w.writerow("file seed arm input_sha output_sha deck_sha coarse_sha score error worst final_sig fine_used k0 k1 k2 k3 k4 seconds".split()+metrics)
        for i,seed in enumerate(listfile.read_text().split()):
            label=f"{i:04d}"
            inp=ind/(label+".txt")
            data=inp.read_bytes()
            got={}
            r=i%len(arms)
            for a,x in arms[r:]+arms[:r]:
                start=time.perf_counter()
                p=subprocess.run([tester,x],input=data,capture_output=True,check=True,timeout=2.08)
                elapsed=time.perf_counter()-start
                assert elapsed<2.,(label,a,elapsed)
                s,e,worst,deck,assign,final_sig,counts=replay(data,p.stdout)
                if known_deck is None:known_deck=deck
                assert deck==known_deck,(label,a,"changed announced deck")
                msg=p.stderr.decode()
                internal=re.search(r"\berror=(\d+)\b",msg)
                official=re.search(r"\bScore = (\d+)\s*$",msg)
                assert internal and official and int(internal[1])==e and int(official[1])==s,(label,a,msg,s,e)
                stat=re.search(r"^Pool (.+)$",msg,re.M)
                ds=stat[1].split() if stat else [""]*len(metrics)
                assert len(ds)==len(metrics)
                h=[counts[1:].count(k) for k in range(5)]
                assert sum(h)==50
                if stat:assert list(map(int,ds[3:9]))==[140-counts[0],*h]
                got[a]=[label,seed,a,sha(data),sha(p.stdout),sha(" ".join(map(str,deck)).encode()),
                        sha(bytes(assign[:360])),s,e,worst,final_sig,140-counts[0],*h,f"{elapsed:.8f}",*ds]
                (folder/a/(label+".txt")).write_bytes(p.stdout)
            common=got["warm"] if "warm" in got else None
            for a,_ in arms:
                row=got[a]
                assert row[6]==got["legacy"][6],(label,a,"coarse assignment changed")
                if row[18]:
                    assert int(row[18])==got["legacy"][8],(a,row)
                    if common:assert (int(row[19]),int(row[20]))==(common[8],common[10]),(label,a,row[19:21],common[8],common[10])
                w.writerow(row)
            out.flush()
            print(label,*[f"{a}:{got[a][8]}({float(got[a][17]):.3f}s)" for a,_ in arms],flush=True)
if __name__=="__main__":main()
