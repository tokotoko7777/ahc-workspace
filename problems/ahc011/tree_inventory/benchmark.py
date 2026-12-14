#!/usr/bin/env python3
"""Official visualizer plus a separate slide replay and connected acyclic component checker."""
import csv,hashlib,json,re,subprocess,sys,time
from pathlib import Path

def sha(b):
    return hashlib.sha256(b).hexdigest()

def replay(payload,out):
    f=payload.split()
    n,t=map(int,f[:2])
    b=[int(chr(x),16) for row in f[2:] for x in row]
    p=b.index(0)
    u=out.strip()
    assert re.fullmatch(rb"[LURD]*",u) and len(u)<=t
    dirs={ord("L"):(0,-1),ord("U"):(-1,0),ord("R"):(0,1),ord("D"):(1,0)}
    for c in u:
        r,col=divmod(p,n);dr,dc=dirs[c]
        a,z=r+dr,col+dc
        assert 0<=a<n and 0<=z<n
        q=a*n+z
        assert b[q]!=0
        b[p],b[q]=b[q],b[p]
        p=q
    largest=0
    done={p}
    for i in range(n*n):
        if i in done:continue
        done.add(i);queue=[i];deg=0
        for a in queue:
            r,c=divmod(a,n)
            for j,(dr,dc) in enumerate(((0,-1),(-1,0),(0,1),(1,0))):
                if not (b[a]>>j&1):continue
                x,y=r+dr,c+dc
                if not (0<=x<n and 0<=y<n):continue
                q=x*n+y
                if b[q]>>(j^2)&1:
                    deg+=1
                    if q not in done:done.add(q);queue.append(q)
        if deg==2*(len(queue)-1):largest=max(largest,len(queue))
    score=(1000000*t-500000*len(u)+t//2)//t if largest==n*n-1 else (500000*largest+(n*n-1)//2)//(n*n-1)
    return score,n,t,largest,int(largest==n*n-1),len(u)

def check(vis,binary,input,out):
    payload=input.read_bytes()
    start=time.perf_counter()
    p=subprocess.run([binary],input=payload,capture_output=True,timeout=3,check=True)
    ms=(time.perf_counter()-start)*1000
    q=replay(payload,p.stdout)
    if ms>=3000:raise ValueError("TLE")
    out.write_bytes(p.stdout)
    actual=subprocess.run([vis,input,out],cwd=out.parent,capture_output=True,text=True,check=True,timeout=5)
    if actual.stdout.strip()!=f"Score = {q[0]}":raise ValueError(f"official mismatch {actual.stdout!r} {q}")
    st=json.loads(p.stderr) if p.stderr.startswith(b"{")else {}
    if st and (st['actual'],st['s'],st['k'])!=(q[0],q[3],q[5]):
        raise ValueError("internal and independent scoring disagree")
    return q,round(ms,3),st,sha(p.stdout)

def main():
    gen,vis,out,profile,endmatch,tree=[Path(p).resolve() for p in sys.argv[1:7]]
    arms={"endmatch":endmatch,"tree_inventory":tree}
    if len(sys.argv)>=8:arms["archived_macro"]=Path(sys.argv[7]).resolve()
    if (out/"scores.csv").exists():raise ValueError("experiment directory already used")
    out.mkdir(parents=True,exist_ok=True)
    m=dict(gen=sha(gen.read_bytes()),vis=sha(vis.read_bytes()),binaries={k:sha(x.read_bytes()) for k,x in arms.items()},inputs={})
    fields=("fallback goal_peak goal_near goals_seen full_seen goals_kept full_attempts attempts legal_restorations legal_full parity_fixes "
            "move_fail reach_fail time_fail lower_bound best_full_k target_ms").split()
    with (out/"scores.csv").open("w",newline="") as f:
        w=csv.writer(f)
        w.writerow(["split","seed","arm","score","n","T","S","full","K","solver_ms","output_sha256",*fields])
        for group in ("dev","holdout"):
            seeds=profile/(group+"-seeds.txt")
            folder=out/group;folder.mkdir(exist_ok=True)
            subprocess.run([gen,seeds],cwd=folder,check=True,timeout=10)
            for i,s in enumerate(map(int,seeds.read_text().split())):
                inp=folder/"in"/f"{i:04}.txt";m["inputs"][str(s)]=sha(inp.read_bytes())
                a=list(arms)
                if i%2:a.reverse()
                summary={}
                for k in a:
                    ans=folder/f"{i:04}-{k}.out"
                    q,ms,d,h=check(vis,arms[k],inp,ans)
                    summary[k]=q[0],q[3],q[5]
                    w.writerow([group,s,k,*q,ms,h,*[d.get(x,"") for x in fields]])
                    f.flush()
                print(group,s,summary,flush=True)
    (out/"manifest.json").write_text(json.dumps(m,indent=2)+"\n")

if __name__=="__main__":
    main()
