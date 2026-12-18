"""Rebuild the observed relation list only; no I/O with judge and no hidden distance used."""
from pathlib import Path
import argparse,fcntl,gzip,hashlib,json,os,re,statistics,subprocess,time
H=Path(__file__).resolve().parent
def sha(x):return hashlib.sha256(x).hexdigest()
def program(args, raw, mode, audit):
    begin=time.perf_counter()
    p=subprocess.run([H/"isolated",str(mode),"audit" if audit else "profile"],
                     input=raw,capture_output=True,check=True,timeout=7.0)
    wall=time.perf_counter()-begin
    w=re.findall(rb"^GRAD_WORK (.*)$",p.stderr,re.M)
    assert len(w)==1,(mode,audit,p.stderr)
    counts=list(map(int,w[0].split()))
    cpu=re.findall(rb"^GRAD_CPU 1 (\d+) (\d+)$",p.stderr,re.M)
    assert len(cpu)==int(not audit),(mode,audit,p.stderr)
    isolated,scale=re.findall(rb"^ISOLATED_CPU (\d+) (\d+)$",p.stderr,re.M)[0]
    j=dict(mode=mode,sha256=sha(p.stdout),clock_s=int(isolated)/int(scale),wall_s=wall,
           fit_cpu_s=None if audit else int(cpu[0][0])/int(cpu[0][1]),work=counts[1:])
    return p.stdout,j

def fixture(D, x, saved_result):
    name=x["name"]
    ip=D/x["origin"]/x["split"]/"in"/(x["file"]+".txt")
    raw=ip.read_bytes();assert sha(raw)==x["input_sha"]
    n,m,q,L,W=map(int,raw.splitlines()[0].split())
    public=b"\n".join(raw.splitlines()[:2+n])+b"\n"
    assert len(public.split())==5+m+4*n
    auth=(H/"comparison_raw"/f"{name}-0.stderr").read_bytes()
    canonical=re.findall(rb"^GRAD_REPLY (.*)$",auth,re.M)
    canonical=[list(map(int,row.split())) for row in canonical]
    log=D/"receipt_refill"/"logical_runs"/(name+"-base.log.gz")
    qraw=re.findall(rb"^QREPLAY (.*)$",gzip.decompress(log.read_bytes()),re.M)
    assert len(canonical)==len(qraw)==x["archived_queries"],(name,len(canonical),len(qraw))
    adapt=int(saved_result["modes"][0]["flow"].split()[3])
    assert 0<adapt<=len(qraw)
    weights=set();trains=0
    edge=lambda a,b:min(a,b)*n+max(a,b)
    for i,(row,can) in enumerate(zip(qraw,canonical,strict=True),1):
        z=list(map(int,row.split()))
        serial,used,refill,train,safe,kind,src,actual,l=z[:9]
        assert serial==used==actual==i
        assert not refill and not kind and src==-1 and train in (0,1) and safe in (0,1)
        assert [i,l]+z[9:]==can,(name,serial)
        shape=tuple(z[9:9+l]);end=tuple(z[9+l:])
        assert len(shape)==len(set(shape)) and len(end)==2*(l-1)
        if not train or i>adapt:continue
        trains+=1
        adj={v:[] for v in shape}
        for a,b in zip(end[::2],end[1::2],strict=True):
            e=edge(a,b);adj[a].append((b,e));adj[b].append((a,e))
        for j,v in enumerate(shape):
            todo=[(v,None,())]
            while todo:
                u,parent,path=todo.pop()
                if len(path)>1 and shape.index(u)>j:
                    weights.update((edge(u,v),f) for f in path)
                todo.extend((to,u,path+(e,)) for to,e in adj[u] if to!=parent)
    tail=[w for w in saved_result["modes"][0]["work"] if w[-2]==0]
    assert len(tail)==1
    work=tail[0][1:]
    edges=len({e for p in weights for e in p})
    assert work[:5]==[n,edges,len(weights),32,4160],(name,work[:5],[n,edges,len(weights),32,4160])
    weight_bytes="".join(f"{a} {b}\n" for a,b in sorted(weights)).encode()
    payload=public+f"{len(weights)}\n".encode()+weight_bytes
    return payload,work,dict(name=name,fixture_sha=sha(payload),public_sha=sha(public),
                             log_sha=sha(log.read_bytes()),orders_sha=sha(weight_bytes),
                             compared_queries=len(qraw),train_prefix=adapt,trained=trains,
                             official_reply_sha=saved_result["modes"][0]["official_receipt_sha"])

def main():
    p=argparse.ArgumentParser()
    p.add_argument("root",type=Path)
    p.add_argument("--profile-lock",type=Path)
    p.add_argument("--cpu",type=int,default=7)
    p.add_argument("--only",type=int)
    args=p.parse_args()
    os.sched_setaffinity(0,{args.cpu})
    audit=json.loads((H/"AUDIT.json").read_bytes())
    manifest=json.loads((H/"FROZEN8.json").read_bytes())["cases"]
    old=(H/"ISOLATED_AUDIT.json")
    if args.profile_lock:
        prior=json.loads(old.read_bytes())["cases"]
        assert len(prior)==len(manifest)
    rows=[]
    timed=bool(args.profile_lock)
    for i,x in enumerate(manifest):
        if args.only is not None and i!=args.only:continue
        raw,work,row=fixture(args.root,x,audit["results"][i])
        results=[]
        if not timed:
            a,aa=program(args,raw,0,True)
            b,bb=program(args,raw,1,True)
            assert aa["work"]==bb["work"]==work and a==b,(i,aa,bb,work)
            row.update(work=work,isolated_result_sha=aa["sha256"])
        else:
            reference=prior[i]
            for k,v in row.items():assert reference[k]==v,(i,k,v,reference[k])
            good=reference["isolated_result_sha"]
            for j in range(3):
                # A/A and A/B in each matched short triplet; alternating placement of B.
                order=[[0,1,0],[1,0,0],[0,0,1]][(i+j)%3]
                with args.profile_lock.open("r") as lk:
                    st=os.fstat(lk.fileno())
                    assert (st.st_dev,st.st_ino)==(65040,1222241)
                    fcntl.flock(lk,fcntl.LOCK_EX)
                    start=time.perf_counter()
                    trip=[]
                    for m in order:
                        left=8-(time.perf_counter()-start)
                        assert left>2.0,(i,j,left)
                        _,v=program(args,raw,m,False)
                        assert v["sha256"]==good and v["work"][:-1]==work[:-1],(i,j,v,work)
                        trip.append(v)
                    lock_s=time.perf_counter()-start
                assert lock_s<8,(i,j,lock_s)
                results.append(dict(order=order,arms=trip,lock_s=lock_s))
            old_cpu=[a["fit_cpu_s"] for t in results for a in t["arms"] if not a["mode"]]
            new_cpu=[a["fit_cpu_s"] for t in results for a in t["arms"] if a["mode"]]
            aa=max(abs(t["arms"][i]["fit_cpu_s"]-t["arms"][j]["fit_cpu_s"])
                   for t in results for i in range(3) for j in range(i+1,3)
                   if t["arms"][i]["mode"]==0 and t["arms"][j]["mode"]==0)
            row.update(work=work,isolated_result_sha=good,fit_cpu_old=statistics.median(old_cpu),
                       fit_cpu_new=statistics.median(new_cpu),max_AA_s=aa,rounds=results)
        rows.append(row)
        print(*(row.get(k,"") for k in ["name","compared_queries","train_prefix","trained","fit_cpu_old","fit_cpu_new","max_AA_s"]),flush=True)
        out=(H/("ISOLATED_PROFILE" if timed else "ISOLATED_AUDIT"))
        out.with_suffix(".json").write_text(json.dumps(dict(cases=rows,binary_sha=sha((H/"isolated").read_bytes()),
                         cpu=args.cpu,timed=timed),indent=2,sort_keys=True)+"\n")
if __name__=="__main__":main()
