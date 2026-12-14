"""Time solvers serially, independently replay every swap, then run official vis."""
import argparse
import csv
import hashlib
import re
import resource
import statistics
import subprocess
import tempfile
import time
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

STATS=("warm_hash","warm_raw","warm_one","warm_full","beams","mirror_done","extra_width",
       "selected_hash","before_pairs","pairs","disjoint","equal_final","late_singles",
       "scans","swept","candidates","blocked","local_tests","audits","capped","polish_us")
HEADER=("split","seed","arm","wall","cpu","score","swaps","errors",*STATS)


def independent(raw,output):
    data=list(map(int,raw.split()))
    actual=list(map(int,output.split()))
    assert sorted(data)==list(range(465)) and actual
    n=30
    rows=[data[r*(r+1)//2:(r+1)*(r+2)//2] for r in range(n)]
    k=actual[0]
    assert 0<=k<=10000 and len(actual)==4*k+1 and len(output.splitlines())==k+1
    steps=iter(actual[1:])
    adjacent={(0,1),(0,-1),(1,0),(1,1),(-1,0),(-1,-1)}
    for r,c,s,t in zip(steps,steps,steps,steps,strict=True):
        assert 0<=c<=r<n and 0<=t<=s<n and (s-r,t-c) in adjacent
        rows[r][c],rows[s][t]=rows[s][t],rows[r][c]
    errors=sum(rows[r][c]>rows[r+1][c+d] for r in range(n-1) for c in range(r+1) for d in (0,1))
    assert errors==0
    return 100000-5*k,k,errors


def timed(exe,case,diag):
    start=time.perf_counter()
    before=resource.getrusage(resource.RUSAGE_CHILDREN)
    p=subprocess.run([exe],input=case,capture_output=True,check=True,timeout=2.0)
    sec=time.perf_counter()-start
    after=resource.getrusage(resource.RUSAGE_CHILDREN)
    cpu=after.ru_utime-before.ru_utime+after.ru_stime-before.ru_stime
    z=tuple(map(int,p.stderr.split()))
    assert sec<2.0
    if diag: assert len(z)==len(STATS) and z[3]==1
    else:
        assert not z
        z=("",)*len(STATS)
    return p.stdout,sec,cpu,z


def pairs(x,y,ids,title):
    p=[int(x[i]["swaps"]) for i in ids]
    q=[int(y[i]["swaps"]) for i in ids]
    d=[a-b for a,b in zip(p,q,strict=True)]
    w=sum(i>0 for i in d)
    t=sum(i==0 for i in d)
    print(title, "swaps",sum(p),"->",sum(q),"saved",sum(d),"W/T/L",w,t,len(d)-w-t,
          "median",statistics.median(d),"worst/best",min(d),ids[d.index(min(d))],max(d),ids[d.index(max(d))])


def analyze(path):
    all_=defaultdict(lambda:defaultdict(dict))
    with path.open() as f:
        for row in csv.DictReader(f):all_[row["split"]][row["arm"]][row["seed"]]=row
    for split,arms in all_.items():
        print(split)
        for arm,case in arms.items():
            v=case.values()
            print(arm,len(case),"score",sum(int(r["score"]) for r in v),
                  "swaps",sum(int(r["swaps"]) for r in v),
                  "wall med/max",statistics.median(float(r["wall"]) for r in v),
                  max(float(r["wall"]) for r in v),
                  "cpu med/max",statistics.median(float(r["cpu"]) for r in v),
                  max(float(r["cpu"]) for r in v),
                  "polish median/max us",statistics.median(int(r["polish_us"] or 0) for r in v),
                  max(int(r["polish_us"] or 0) for r in v))
            if arm!="bare":
                print("counts",{k:sum(int(r[k]) for r in v) for k in (*STATS[4:7],*STATS[9:-1])})
        if "fixed" not in arms:continue
        ids=list(arms["fixed"])
        for x,y in (("fixed","fixed_pair"),("fixed","portfolio"),("portfolio","portfolio_pair")):
            pairs(arms[x],arms[y],ids,y+" vs "+x)
        xf,yf=arms["portfolio"],arms["portfolio_pair"]
        same=[i for i in ids if xf[i]["selected_hash"]==yf[i]["selected_hash"]]
        print("portfolio selected same start",len(same),"/",len(ids))
        if same:pairs(xf,yf,same,"same portfolio start subset")


def run(a):
    with (a.root/"cases.csv").open() as f: group=list(csv.DictReader(f))
    a.out.mkdir(parents=True,exist_ok=True)
    arms=[("fixed",a.fixed),("fixed_pair",a.pair),("portfolio",a.port),("portfolio_pair",a.portpair)]
    queue=[]
    for i,row in enumerate(group):
        case=a.root/row["filename"]
        raw=case.read_bytes()
        assert hashlib.sha256(raw).hexdigest()==row["sha256"]
        if row["split"]=="smoke": modes=[("bare",a.bare)]
        else: modes=arms[i%len(arms):]+arms[:i%len(arms)]
        warm=None
        for arm,exe in modes:
            out,sec,cpu,st=timed(exe,raw,arm!="bare")
            if arm!="bare":
                if warm is None:warm=st[:4]
                else: assert warm==st[:4],(row,arm,warm,st[:4])
                if arm in ("fixed","fixed_pair"):assert st[8]==st[2]
            p=a.out/f'{row["seed"]}-{arm}.out'
            p.write_bytes(out)
            queue.append(((row["split"],row["seed"],arm,f"{sec:.6f}",f"{cpu:.6f}"),raw,out,st,case,p))
        if (i+1)%5==0 or i==len(group)-1: print(f"Timed {i+1}/{len(group)}",flush=True)
    def check(item):
        row,raw,out,st,case,p=item
        result=independent(raw,out)
        if row[2]!="bare": assert st[8]-2*st[9]-st[12]==result[1],(row,st,result)
        with tempfile.TemporaryDirectory() as tmp:
            vis=subprocess.run([a.vis,case,p],cwd=tmp,text=True,capture_output=True,check=True,timeout=40)
            m=re.fullmatch(r"Score = (\d+)\s*",vis.stdout)
            assert m and int(m[1])==result[0],(case,vis.stdout,vis.stderr,result)
        return (*row,*result,*st)
    with a.csv.open("w",newline="") as f,ThreadPoolExecutor(max_workers=3) as pool:
        out=csv.writer(f,lineterminator="\n");out.writerow(HEADER)
        for row in pool.map(check,queue):
            out.writerow(row);f.flush()
    print("Official and independent agree on",len(queue),"outputs",flush=True)
    analyze(a.csv)


p=argparse.ArgumentParser(description=__doc__)
m=p.add_subparsers(dest="mode",required=True)
r=m.add_parser("run")
for key in ("root","out","vis","fixed","pair","port","portpair","bare","csv"):
    r.add_argument(key,type=Path)
m.add_parser("analyze").add_argument("csv",type=Path)
a=p.parse_args()
for name,item in vars(a).items():
    if isinstance(item,Path):setattr(a,name,item.resolve())
if a.mode=="run":run(a)
else:analyze(a.csv)
