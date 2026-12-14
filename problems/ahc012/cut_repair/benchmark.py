#!/usr/bin/env python3
import argparse,csv,hashlib,json,re,subprocess,time
from collections import Counter
from pathlib import Path

def sha(b): return hashlib.sha256(b).hexdigest()
def independent(data,output):
    f=list(map(int,data.split()))
    n,k=f[:2];a=f[2:12];fruit=list(zip(f[12::2],f[13::2],strict=True))
    assert len(fruit)==n
    z=list(map(int,output.split()));m=z[0]
    if m<0 or m>k or len(z)!=1+4*m:raise ValueError("bad cut count")
    line=[]
    for x,y,u,v in zip(z[1::4],z[2::4],z[3::4],z[4::4],strict=True):
        if (x,y)==(u,v) or max(abs(x),abs(y),abs(u),abs(v))>10**9:
            raise ValueError("bad line coordinates")
        line.append((y-v,u-x,(u-x)*y-(v-y)*x))
    p=Counter();discarded=0
    for x,y in fruit:
        q=0
        for a1,b1,c1 in line:
            t=a1*x+b1*y-c1
            if t==0:
                discarded+=1;break
            q=(q<<1)|(t>0)
        else:p[q]+=1
    b=Counter(p.values());h=[b[d] for d in range(1,11)]
    missing=[max(0,x-y)for x,y in zip(a,h,strict=True)]
    total=sum(a);served=total-sum(missing)
    return (2000000*served+total)//(2*total),served,total,m,discarded,a,h,missing

def run(vis,solver,case,dest):
    t=time.perf_counter()
    result=subprocess.run([solver],input=case.read_bytes(),capture_output=True,check=True,timeout=3)
    ms=(time.perf_counter()-t)*1000
    if ms>=3000:raise ValueError("TLE")
    a=independent(case.read_bytes(),result.stdout)
    dest.write_bytes(result.stdout)
    official=subprocess.run([vis,case,dest],cwd=case.parent,capture_output=True,check=True,text=True,timeout=3)
    if official.stdout.strip()!=f"Score = {a[0]}":raise ValueError((case,solver,official.stdout,a))
    if result.stderr.startswith(b"{"):
        tele=json.loads(result.stderr)
        if (tele["served"],tele["hist"])!=(a[1],a[6]):
            raise ValueError("internal and independent histogram disagree")
    else:
        m=re.fullmatch(rb"served=(\d+) diagonal=(\d+)\s*",result.stderr)
        if not m or int(m[1])!=a[1]:raise ValueError("legacy stats disagree")
        tele={}
    if a[4]!=0:raise ValueError("unexpected berry on cut")
    return a,round(ms,3),tele,sha(result.stdout)

def main():
    p=argparse.ArgumentParser()
    for k in ("gen","vis","dir","out"):
        p.add_argument(k,type=Path)
    p.add_argument("arms",nargs="+",help="named arms: name=full_path")
    z=p.parse_args()
    gen,vis,sd,out=(getattr(z,k).resolve()for k in ("gen","vis","dir","out"))
    arms={k:Path(x).resolve()for k,x in (v.split("=",1)for v in z.arms)}
    out.mkdir(parents=True,exist_ok=True)
    if (out/"scores.csv").exists():raise ValueError("need unused results directory")
    fields=("frozen iters moves slants tilted_final sweeps removals events finish_ms frozen_hist").split()
    meta=dict(gen=sha(gen.read_bytes()),vis=sha(vis.read_bytes()),bins={k:sha(x.read_bytes())for k,x in arms.items()},inputs={})
    with (out/"scores.csv").open("w",newline="") as f:
        w=csv.writer(f)
        w.writerow(["split","seed","arm","score","served","target","cuts","discarded","solver_ms","output_sha256",
                    *fields,*[f"a{i}"for i in range(1,11)],*[f"b{i}"for i in range(1,11)],*[f"miss{i}"for i in range(1,11)]])
        for split in ("dev","holdout"):
            d=out/split;d.mkdir(exist_ok=True)
            seedfile=sd/(split+"-seeds.txt")
            subprocess.run([gen,seedfile],cwd=d,check=True,timeout=10)
            for i,s in enumerate(map(int,seedfile.read_text().split())):
                q=d/"in"/f"{i:04}.txt";meta["inputs"][str(s)]=sha(q.read_bytes())
                order=list(arms) if i%2==0 else list(arms)[::-1]
                report={}
                for k in order:
                    ans=d/f"{i:04}-{k}.out"
                    (score,served,total,cuts,lost,a,h,unmet),ms,t,digest=run(vis,arms[k],q,ans)
                    w.writerow([split,s,k,score,served,total,cuts,lost,ms,digest,*[t.get(x,"")for x in fields],*a,*h,*unmet])
                    f.flush()
                    report[k]=(score,served,total)
                print(split,s,report,flush=True)
    (out/"manifest.json").write_text(json.dumps(meta,indent=2)+"\n")
if __name__=="__main__":
    main()
