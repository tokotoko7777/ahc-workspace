#!/usr/bin/env python3
"""Compare sealed identical-deck protocols, checking official and integer replay."""
import csv
import hashlib
import math
from pathlib import Path
import re
import subprocess
import sys
import time

metrics="old first warm warm_mid warm_fine shared used attempts accepted penult both beyond scans cache builds resets gain gain_beyond finepairs vartests".split()

def replay(data,output):
    n,m,l,u,*targets=map(int,data.split())
    assert n==500 and m==50 and len(targets)==m and all(l<=x<=u for x in targets)
    rows=output.splitlines()
    assert len(rows)==2
    deck,assign=(tuple(map(int,row.split())) for row in rows)
    assert len(deck)==len(assign)==n
    assert all(1<=v<=u for v in deck) and all(0<=j<=m for j in assign)
    sums=[0]*(m+1);middle=[0]*(m+1);fine=[0]*(m+1)
    for i,(value,j) in enumerate(zip(deck,assign,strict=True)):
        sums[j]+=value
        if 220<=i<360:middle[j]+=1
        if i>=360:fine[j]+=1
    assert all(x==2 for x in middle[1:]) and max(fine[1:])<=4
    residual=[abs(b-s) for b,s in zip(targets,sums[1:],strict=True)]
    E=sum(residual)
    score=math.floor((20-math.log10(1+E))*5e7+.5)
    return score,E,max(residual),deck,assign,tuple(fine)

def sha(bytestr):return hashlib.sha256(bytestr).hexdigest()
def sig(a):
    h=0xcbf29ce484222325
    for x in a:h=((h^x)*0x100000001b3)&((1<<64)-1)
    return h

def main():
    tester,indir,seeds,folder,*arms=sys.argv[1:]
    tester,indir,seeds,folder=[Path(x).resolve() for x in (tester,indir,seeds,folder)]
    arms=[(a,Path(p).resolve()) for a,p in (p.split("=",1) for p in arms)]
    folder.mkdir(parents=True,exist_ok=False)
    for a,_ in arms:(folder/a).mkdir()
    header=("file seed arm input_sha output_sha deck_sha coarse_sha middle_sig fine_sig score error "
            "worst fine_used k0 k1 k2 k3 k4 seconds").split()+metrics
    known_deck=None
    with (folder/"results.csv").open("w",newline="") as out:
        w=csv.writer(out);w.writerow(header)
        for k,seed in enumerate(seeds.read_text().split()):
            file=f"{k:04d}";data=(indir/(file+".txt")).read_bytes()
            seen={};shapes={}
            z=k%len(arms)
            for tag,exe in arms[z:]+arms[:z]:
                t=time.perf_counter()
                p=subprocess.run([tester,exe],input=data,capture_output=True,check=True,timeout=2.08)
                sec=time.perf_counter()-t
                assert sec<2.,(file,tag,sec)
                score,e,worst,deck,assign,fine=replay(data,p.stdout)
                if known_deck is None:known_deck=deck
                assert deck==known_deck,(file,tag,"sealed deck changed")
                message=p.stderr.decode()
                raw=re.search(r"\berror=(\d+)\b",message)
                judge=re.search(r"\bScore = (\d+)\s*$",message)
                trace=re.search(r"^Cross (.+)$",message,re.M)
                ds=trace[1].split() if trace else [""]*len(metrics)
                assert raw and judge and int(raw[1])==e and int(judge[1])==score and len(ds)==len(metrics),(file,tag,e,score,message)
                assert not trace or int(ds[6])==140-fine[0]
                if not trace and tag!="v1":assert tag.startswith("bare_")
                shape=(assign[:220],assign[220:360],fine[1:])
                shapes[tag]=shape
                seen[tag]=[file,seed,tag,sha(data),sha(p.stdout),sha(" ".join(map(str,deck)).encode()),
                           sha(bytes(shape[0])),sig(shape[1]),sig(assign[360:]),score,e,worst,140-fine[0],
                           *[fine[1:].count(i) for i in range(5)],f"{sec:.8f}",*ds]
                (folder/tag/(file+".txt")).write_bytes(p.stdout)
            start=seen["warm"];base=seen["v1"]
            for tag,_ in arms:
                g=seen[tag]
                assert shapes[tag][0]==shapes["warm"][0],(file,tag,"first 220 assignments changed")
                if tag in ("v1","warm","fine","bare_fine"):
                    assert shapes[tag][1]==shapes["warm"][1],(file,tag,"fixed control changed penultimate pool")
                if tag=="only":assert shapes[tag][2]==shapes["warm"][2],(file,tag,"2+2 changed pile cardinality")
                if g[19]:
                    assert (int(g[21]),int(g[22]),int(g[23]),int(g[24]))==(start[10],start[7],start[8],7000),(file,tag,g[21:25],start)
                w.writerow(g)
            out.flush()
            print(file,*[f"{tag}:{seen[tag][10]}({float(seen[tag][18]):.3f}s)" for tag,_ in arms],flush=True)
if __name__=="__main__":main()
