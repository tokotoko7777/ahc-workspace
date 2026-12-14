"""Serial matched-time solvers, then official scoring and independent exact 3D checks."""
import argparse
import csv
import hashlib
import itertools
import re
import resource
import statistics
import subprocess
import tempfile
import time
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
from pathlib import Path

AXES=(0,1,2)
ROT=[]
for perm in itertools.permutations(AXES):
    parity=(-1)**sum(perm[i]>perm[j] for i,j in itertools.combinations(AXES,2))
    for sign in itertools.product((-1,1),repeat=3):
        if parity*sign[0]*sign[1]*sign[2]==1:
            ROT.append((perm,sign))

STATS=("warm","trials","anchored","growth_arms","frames","prefixes","blocked","commits",
       "grew_voxels","grew_best_updates","unmatched_before_pad","unmatched_after_pad")
METRICS=("score","unmatched","reciprocal","shared","shared_voxels","largest","singles_shared",
         "blocks","sum_volume0","sum_volume1")
FIELDS=("split","d","seed","arm","wall","cpu",*METRICS,*STATS)


def canonical(points):
    mn=[min(p[k] for p in points) for k in AXES]
    return {tuple(p[k]-mn[k] for k in AXES) for p in points}


def same_shape(a,b):
    if len(a)!=len(b): return False
    if len(a)==1: return True
    goal=canonical(a)
    for perm,sign in ROT:
        rotated=[tuple(v[perm[k]]*sign[k] for k in AXES) for v in b]
        if canonical(rotated)==goal: return True
    return False


def verify(case,raw):
    data=case.decode().split()
    d=int(data[0])
    ids,*flat=map(int,raw.split())
    assert ids>=1 and len(flat)==2*d**3 and all(0<=x<=ids for x in flat)
    points=[defaultdict(set),defaultdict(set)]
    for t in range(2):
        got_f,got_r=set(),set()
        for j,label in enumerate(flat[t*d**3:(t+1)*d**3]):
            if label==0: continue
            x,y,z=j//(d*d),j//d%d,j%d
            got_f.add((z,x))
            got_r.add((z,y))
            points[t][label].add((x,y,z))
        want=[{(z,a) for z in range(d) for a in range(d) if data[1+(2*t+k)*d+z][a]=="1"}
              for k in range(2)]
        assert [got_f,got_r]==want
        for block in points[t].values():
            if len(block)<=1: continue
            start=next(iter(block))
            q=[start]
            vis={start}
            for p in q:
                for k in AXES:
                    for dv in (-1,1):
                        v=list(p)
                        v[k]+=dv
                        r=tuple(v)
                        if r in block and r not in vis:
                            q.append(r)
                            vis.add(r)
            assert vis==block,"disconnected polycube"
    unmatched=shared=shared_voxels=largest=singles=0
    recip=Fraction(0)
    for i in range(1,ids+1):
        a,b=points[0][i],points[1][i]
        if a and b:
            assert same_shape(a,b),"not a proper rotation+translation"
            recip+=Fraction(1,len(a))
            shared+=1
            shared_voxels+=len(a)
            largest=max(largest,len(a))
            singles+=len(a)==1
        else:
            assert a or b,"unused label"
            unmatched+=len(a)+len(b)
    exact=((recip+unmatched)*10**9+Fraction(1,2)).__floor__()
    return (exact,unmatched,f"{float(recip):.12f}",shared,shared_voxels,largest,singles,
            ids,*[sum(len(block) for block in side.values()) for side in points])


def measure(exe,case,diagnostic):
    before=resource.getrusage(resource.RUSAGE_CHILDREN)
    start=time.perf_counter()
    p=subprocess.run([exe],input=case,capture_output=True,check=True,timeout=6)
    wall=time.perf_counter()-start
    after=resource.getrusage(resource.RUSAGE_CHILDREN)
    cpu=(after.ru_utime-before.ru_utime)+(after.ru_stime-before.ru_stime)
    msg=p.stderr.decode().split()
    assert wall<6 and (len(msg)==len(STATS) if diagnostic else not msg),(wall,msg)
    if diagnostic:
        vals=tuple(map(int,msg))
        assert vals[0]!=0 and vals[-1]<=vals[-2]
    else: vals=("",)*len(STATS)
    return p.stdout,wall,cpu,vals


def benchmark(a):
    cases=list(csv.DictReader((a.root/"cases.csv").open()))
    args=[("original",a.original),("long_control",a.control),("absorb",a.candidate)]
    rows=[]
    a.out.mkdir(parents=True,exist_ok=True)
    for i,c in enumerate(cases):
        path=a.root/c["filename"]
        raw=path.read_bytes()
        assert hashlib.sha256(raw).hexdigest()==c["sha256"]
        modes=args[i%len(args):]+args[:i%len(args)] if c["split"]!="smoke" else [("bare",a.bare)]
        warm=None
        for name,exe in modes:
            ans,wall,cpu,stats=measure(exe,raw,name!="bare")
            if name!="bare":
                if warm is None: warm=stats[0]
                assert warm==stats[0],"first fifteen runs diverged"
            output=a.out/f'{c["seed"]}-{name}.out'
            output.write_bytes(ans)
            rows.append(((c["split"],c["d"],c["seed"],name,f"{wall:.6f}",f"{cpu:.6f}"),
                         stats,raw,ans,path,output))
        if (i+1)%5==0 or i==len(cases)-1: print(f"timed case {i+1}/{len(cases)}",flush=True)
    # No verifier ran concurrently with a timed solver.
    def score_one(row):
        base,stats,raw,ans,path,output=row
        metrics=verify(raw,ans)
        if base[3]!="bare":
            assert stats[-1]==metrics[1],(stats,metrics)
        with tempfile.TemporaryDirectory() as tmp:
            p=subprocess.run([a.vis,path,output],cwd=tmp,capture_output=True,text=True,check=True,timeout=45)
            m=re.fullmatch(r"Score = (\d+)\s*",p.stdout)
            assert m and int(m[1])==metrics[0],(path,p.stdout,p.stderr,metrics)
        return (*base,*metrics,*stats)
    with a.csv.open("w",newline="") as f, ThreadPoolExecutor(max_workers=3) as pool:
        w=csv.writer(f,lineterminator="\n")
        w.writerow(FIELDS)
        for row in pool.map(score_one,rows):
            w.writerow(row)
            f.flush()
    print(f"{len(rows)} official vs independent exact scores matched",flush=True)
    analyze(a.csv)


def pair(a,b,ids,title):
    x=[int(a[i]["score"]) for i in ids]
    y=[int(b[i]["score"]) for i in ids]
    q=[j/i for i,j in zip(x,y,strict=True)]
    w=sum(r<1 for r in q)
    t=sum(r==1 for r in q)
    print(title,"sum",sum(x),"->",sum(y),"ratio",sum(y)/sum(x),"W/T/L",w,t,len(q)-w-t,
          "mean/median",statistics.mean(q),statistics.median(q),"max",max(q),ids[q.index(max(q))],
          "over10/25%",sum(r>1.10 for r in q),sum(r>1.25 for r in q))
    return q


def analyze(path):
    by=defaultdict(lambda:defaultdict(dict))
    with path.open() as f:
        for row in csv.DictReader(f): by[row["split"]][row["arm"]][row["seed"]]=row
    for split,d in by.items():
        print(split)
        for arm,v in d.items():
            vals=v.values()
            opts=("unmatched","shared","shared_voxels","singles_shared","blocks")
            print(arm,len(v),"sum",sum(int(r["score"]) for r in vals),
                  "reciprocal",round(sum(float(r["reciprocal"]) for r in vals),8),
                  *[sum(int(r[k]) for r in vals) for k in opts],
                  "median/max wall",statistics.median(float(r["wall"]) for r in vals),
                  max(float(r["wall"]) for r in vals),
                  "median/max cpu",statistics.median(float(r["cpu"]) for r in vals),
                  max(float(r["cpu"]) for r in vals),
                  "stats totals",*[sum(int(r[k] or 0) for r in vals) for k in STATS[1:]])
        if "original" not in d: continue
        ids=list(d["original"])
        pair(d["original"],d["long_control"],ids,"long/original")
        pair(d["original"],d["absorb"],ids,"absorb/original")
        pair(d["long_control"],d["absorb"],ids,"absorb/long")
        for dim in range(5,15):
            ii=[i for i in ids if int(d["original"][i]["d"])==dim]
            pair(d["long_control"],d["absorb"],ii,f"D={dim}")


p=argparse.ArgumentParser(description=__doc__)
s=p.add_subparsers(dest="mode",required=True)
r=s.add_parser("run")
for key in ("root","out","vis","original","control","candidate","bare","csv"):
    r.add_argument(key,type=Path)
a=s.add_parser("analyze")
a.add_argument("csv",type=Path)
args=p.parse_args()
for k,v in vars(args).items():
    if isinstance(v,Path): setattr(args,k,v.resolve())
if args.mode=="run": benchmark(args)
else: analyze(args.csv)
