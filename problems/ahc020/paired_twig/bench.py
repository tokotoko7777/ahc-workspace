"""Sequential solver timing, then official vis and independent integer scoring."""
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

STATS=("warm_hash","warm_cost","warm_mst_cost","warm_joint_cost","warm_ms","mst_steps",
       "joint_steps","extra_steps","single_trials","single_legal","single_best",
       "twig_trials","twig_pairs","twig_legal","twig_accepted","twig_best","both_only",
       "frontiers","allocations","actual_wire_trials","two_recipients","twig_dtotal",
       "twig_dwire","twig_dradio","net_misses","cpp_radio","cpp_wire")
FIELDS=("split","seed","k","arm","wall","cpu","score","total","radio","wire","listeners",
        "active","zero_power_relays","edges",*STATS)


def score(cost,have,k):
    if have<k:
        num,den=10**6*(have+1),k
    else:
        num,den=10**6*(cost+110000000),cost+10000000
    return (2*num+den)//(2*den)


def verify(case,ans):
    tok=list(map(int,case.split()))
    n,m,k=tok[:3]
    i=3
    stations=list(zip(tok[i:i+2*n:2],tok[i+1:i+2*n:2],strict=True))
    i+=2*n
    edges=[(u-1,v-1,w) for u,v,w in zip(tok[i:i+3*m:3],tok[i+1:i+3*m:3],tok[i+2:i+3*m:3],strict=True)]
    i+=3*m
    houses=list(zip(tok[i::2],tok[i+1::2],strict=True))
    assert n==100 and len(stations)==n and len(edges)==m and len(houses)==k
    out=list(map(int,ans.split()))
    assert len(out)==n+m and len(ans.splitlines())==2
    p=out[:n]
    b=out[n:]
    assert all(0<=x<=5000 for x in p) and all(x in (0,1) for x in b)
    graph=[[] for _ in range(n)]
    wires=0
    for (u,v,w),on in zip(edges,b,strict=True):
        if on:
            graph[u].append(v)
            graph[v].append(u)
            wires+=w
    qu=[0]
    reachable={0}
    for v in qu:
        for u in graph[v]:
            if u not in reachable:
                qu.append(u)
                reachable.add(u)
    assert all(v in reachable for v,x in enumerate(p) if x>0)
    rays=[(stations[v][0],stations[v][1],p[v]**2) for v in sorted(reachable) if p[v]>0]
    have=sum(any((x-a)**2+(y-b)**2<=r2 for a,b,r2 in rays) for x,y in houses)
    assert have==k,(have,k)
    rad=sum(x*x for x in p)
    total=rad+wires
    return (score(total,have,k),total,rad,wires,have,sum(x>0 for x in p),
            sum(p[v]==0 and v!=0 for v in reachable),sum(b))


def measure(exe,raw,diag):
    t0=time.perf_counter()
    old=resource.getrusage(resource.RUSAGE_CHILDREN)
    p=subprocess.run([exe],input=raw,capture_output=True,check=True,timeout=2)
    wall=time.perf_counter()-t0
    new=resource.getrusage(resource.RUSAGE_CHILDREN)
    cpu=new.ru_utime-old.ru_utime+new.ru_stime-old.ru_stime
    assert wall<2,(exe,wall)
    vals=tuple(map(int,p.stderr.split()))
    if diag:
        assert len(vals)==len(STATS) and vals[0]!=0
        assert vals[5]==vals[6]==12000,(exe,vals)
    else:
        assert not vals
        vals=("",)*len(STATS)
    return p.stdout,wall,cpu,vals


def benchmark(a):
    a.out.mkdir(parents=True,exist_ok=True)
    group=list(csv.DictReader((a.root/"cases.csv").open()))
    queue=[]
    ordered=[("warm",a.warm),("singles",a.control),("twig",a.twig)]
    for i,r in enumerate(group):
        p=a.root/r["filename"]
        contents=p.read_bytes()
        assert hashlib.sha256(contents).hexdigest()==r["sha256"]
        modes=[("bare",a.bare)] if r["split"]=="smoke" else ordered[i%3:]+ordered[:i%3]
        same=None
        for arm,exe in modes:
            stdout,sec,cpu,stats=measure(exe,contents,arm!="bare")
            if arm!="bare":
                if same is None: same=stats[:4]
                assert same==stats[:4],(r,arm,same,stats[:4])
            out=a.out/f'{r["seed"]}-{arm}.out'
            out.write_bytes(stdout)
            queue.append(((r["split"],r["seed"],r["k"],arm,f"{sec:.6f}",f"{cpu:.6f}"),
                          stats,contents,stdout,p,out))
        if (i+1)%5==0 or i==len(group)-1: print(f"timed {i+1}/{len(group)} cases",flush=True)
    def official_and_local(payload):
        fields,stats,raw,ans,case,out=payload
        metrics=verify(raw,ans)
        if fields[3]!="bare":
            assert metrics[2:4]==stats[-2:]
            assert metrics[1]<=stats[1]
        with tempfile.TemporaryDirectory() as t:
            z=subprocess.run([a.vis,case,out],cwd=t,text=True,capture_output=True,check=True,timeout=30)
            p=re.fullmatch(r"Score = (\d+)\s*",z.stdout)
            assert p and int(p[1])==metrics[0],(case,z.stdout,z.stderr,metrics)
        return (*fields,*metrics,*stats)
    with a.csv.open("w",newline="") as f,ThreadPoolExecutor(max_workers=3) as pool:
        w=csv.writer(f,lineterminator="\n")
        w.writerow(FIELDS)
        for row in pool.map(official_and_local,queue):
            w.writerow(row);f.flush()
    print(f"{len(queue)} official and independent checks passed",flush=True)
    analyze(a.csv)


def analyze(p):
    by=defaultdict(lambda:defaultdict(dict))
    with p.open() as f:
        for row in csv.DictReader(f):by[row["split"]][row["arm"]][row["seed"]]=row
    for split,arms in by.items():
        print(split)
        for arm,case in arms.items():
            vals=case.values()
            costs={k:sum(int(r[k]) for r in vals) for k in
                   ("score","total","radio","wire","active","zero_power_relays","edges")}
            print(arm,len(vals),costs,"wall med/max",statistics.median(float(r["wall"]) for r in vals),
                  max(float(r["wall"]) for r in vals),"cpu med/max",statistics.median(float(r["cpu"]) for r in vals),
                  max(float(r["cpu"]) for r in vals))
            if arm in ("singles","twig"):
                print("counts",{k:sum(int(r[k]) for r in vals) for k in STATS[7:-2]})
        if "twig" not in arms:continue
        ids=list(arms["twig"])
        for arm in ("warm","singles"):
            a=[int(arms[arm][s]["score"]) for s in ids]
            b=[int(arms["twig"][s]["score"]) for s in ids]
            diff=[y-x for x,y in zip(a,b,strict=True)]
            print("twig vs",arm,"change",sum(diff),"W/T/L",sum(v>0 for v in diff),sum(v==0 for v in diff),
                  sum(v<0 for v in diff),"median",statistics.median(diff),"worst/best",
                  min(diff),ids[diff.index(min(diff))],max(diff),ids[diff.index(max(diff))])


q=argparse.ArgumentParser(description=__doc__)
m=q.add_subparsers(dest="mode",required=True)
r=m.add_parser("run")
for k in ("root","out","vis","warm","control","twig","bare","csv"):r.add_argument(k,type=Path)
m.add_parser("analyze").add_argument("csv",type=Path)
a=q.parse_args()
for k,v in vars(a).items():
    if isinstance(v,Path):setattr(a,k,v.resolve())
if a.mode=="run":benchmark(a)
else:analyze(a.csv)
