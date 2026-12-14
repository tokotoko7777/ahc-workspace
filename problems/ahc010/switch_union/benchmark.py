#!/usr/bin/env python3
import csv, hashlib, json, os, re, subprocess, sys, time
from pathlib import Path
pairs=(((0,1),),((0,3),),((2,3),),((1,2),),((0,1),(2,3)),((0,3),(1,2)),((0,2),),((1,3),))
S=30
def sha(x):
    return hashlib.sha256(x).hexdigest()

def replay(inp,ans):
    ts=b"".join(inp.split())
    if len(ts)!=S*S or any(c<48 or c>55 for c in ts) or not re.fullmatch(rb"[0123]{900}\n",ans):
        raise ValueError("unexpected tiles or output format")
    owner=[[-1]*4 for _ in range(S*S)]
    k=0
    for i,(raw,rot) in enumerate(zip(ts,ans,strict=False)):
        for a,b in pairs[raw-48]:
            owner[i][(a-(rot-48))%4]=owner[i][(b-(rot-48))%4]=k
            k+=1
    parent=list(range(k));size=[1]*k;deg=[0]*k
    def find(x):
        while parent[x]!=x:
            parent[x]=parent[parent[x]]
            x=parent[x]
        return x
    def edge(a,b):
        if a<0 or b<0:return
        deg[a]+=1;deg[b]+=1
        a,b=find(a),find(b)
        if a!=b:
            if size[a]<size[b]:a,b=b,a
            parent[b]=a
            size[a]+=size[b]
    for i in range(S*S):
        if i%S+1<S: edge(owner[i][2],owner[i+1][0])
        if i//S+1<S: edge(owner[i][3],owner[i+S][1])
    invalid={find(i) for i,d in enumerate(deg) if d!=2}
    a,b=(sorted((size[i] for i in range(k) if i==parent[i] and i not in invalid),reverse=True)+[0,0])[:2]
    return a*b,a,b

def compare(vis,exe,payload,p,out):
    start=time.monotonic()
    proc=subprocess.run([str(exe)],input=payload,capture_output=True,check=True,timeout=2)
    ms=(time.monotonic()-start)*1e3
    if ms>=2000:raise ValueError("timeout")
    score,l1,l2=replay(payload,proc.stdout)
    out.write_bytes(proc.stdout)
    r=subprocess.run([str(vis),str(p),str(out)],cwd=out.parent,capture_output=True,text=True,check=True,timeout=5)
    if r.stdout.strip()!=f"Score = {score}":raise ValueError(f"official disagrees: {r.stdout!r} != {score}")
    stats=json.loads(proc.stderr)
    if (stats["score"],stats["L1"],stats["L2"])!=(score,l1,l2):
        raise ValueError(f"internal disagrees with independent replay: {stats}")
    if score<stats["patch_left"]*stats["patch_right"]:
        raise ValueError("lost guaranteed two disjoint internal cycles")
    return score,l1,l2,round(ms,3),sha(proc.stdout),stats

def main():
    gen,vis,out,base,variant,seedroot=[Path(x).resolve() for x in sys.argv[1:7]]
    if (out/"scores.csv").exists():raise ValueError("want unused output directory")
    out.mkdir(parents=True,exist_ok=True)
    bins={"baseline":base,"switch_union":variant}
    prov={"gen":sha(gen.read_bytes()),"vis":sha(vis.read_bytes()),"binaries":{k:sha(v.read_bytes()) for k,v in bins.items()},"inputs":{}}
    fields="fuse left right raw_left raw_right best_flips_left best_flips_right iters_left iters_right accepted_left accepted_right patches_left patches_right patch_left patch_right pick_left pick_right".split()
    record=out/"answer.txt"
    with (out/"scores.csv").open("w",newline="") as f:
        w=csv.writer(f)
        w.writerow(["split","seed","arm","score","L1","L2","solver_ms","output_sha256",*fields])
        for split in ("dev","holdout"):
            d=out/split;d.mkdir(exist_ok=True)
            sd=seedroot/(split+"-seeds.txt")
            seeds=[int(x) for x in sd.read_text().split()]
            subprocess.run([str(gen),str(sd)],cwd=d,check=True,timeout=10)
            for j,seed in enumerate(seeds):
                p=d/"in"/f"{j:04}.txt";payload=p.read_bytes()
                prov["inputs"][str(seed)]=sha(payload)
                result={}
                arms=list(bins) if j%2==0 else list(reversed(bins))
                for a in arms:
                    s,l1,l2,ms,digest,stats=compare(vis,bins[a],payload,p,record)
                    w.writerow([split,seed,a,s,l1,l2,ms,digest,*[stats[k] for k in fields]])
                    f.flush()
                    result[a]=s,l1,l2
                    (d/f"{j:04}-{a}.out").write_bytes(record.read_bytes())
                print(split,seed,{"base":result["baseline"],"new":result["switch_union"]},flush=True)
    (out/"manifest.json").write_text(json.dumps(prov,indent=2)+'\n')
if __name__=="__main__":
    main()
