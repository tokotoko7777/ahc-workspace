import argparse,fcntl,hashlib,json,os,re,subprocess,time
from pathlib import Path
H=Path(__file__).resolve().parent
def sha(x):return hashlib.sha256(x).hexdigest()
def trial(i,mode,audit):
    r=subprocess.run([H/"fit",str(i),str(mode),"audit" if audit else "time"],
                     capture_output=True,check=True,timeout=6.0)
    w=re.findall(rb"^GRAD_WORK (.*)$",r.stderr,re.M)
    d=re.findall(rb"^DENSE (.*)$",r.stderr,re.M)
    assert len(w)==len(d)==1
    w=list(map(int,w[0].split()))
    n,p,c,q,s=d[0].decode().split()
    assert w[1]==int(n) and w[4]==int(p)==32 and w[5]==4160 and w[6]==0
    work=dict(n=w[1],edges=w[2],orders=w[3],particles=w[4],steps=w[5],trajectory=w[7] if audit else None)
    return r.stdout,dict(mode=mode,work=work,dense_s=float(s),total_cpu=int(c)/int(q),
                         whole_sha=sha(r.stdout))
def main():
    p=argparse.ArgumentParser();p.add_argument('--lock',type=Path);p.add_argument('--cpu',type=int,default=7)
    args=p.parse_args();os.sched_setaffinity(0,{args.cpu})
    aa=H/'AUDIT.json'
    prev=json.loads(aa.read_text())["results"] if args.lock else None
    path=H/('PROFILE.json' if args.lock else 'AUDIT.json')
    out=[]
    for i in range(16):
        if args.lock:
            old=prev[i]
            assert old["id"]==i
            base=old["reference"]
            order=[0,0,1,2]
            rot=i%4;order=order[rot:]+order[:rot]
            with args.lock.open('r') as lk:
                stat=os.fstat(lk.fileno());assert(stat.st_dev,stat.st_ino)==(65040,1222241)
                fcntl.flock(lk,fcntl.LOCK_EX)
                t=time.perf_counter()
                results=[]
                for mode in order:
                    assert time.perf_counter()-t<6.0
                    _,x=trial(i,mode,False)
                    assert x["whole_sha"]==base["whole_sha"]
                    assert {k:v for k,v in x["work"].items() if k!="trajectory"}=={
                        k:v for k,v in base["work"].items() if k!="trajectory"}
                    results.append(x)
                wall=time.perf_counter()-t
            assert wall<8
            row=dict(id=i,order=order,results=results,wall_s=wall)
            print(i,*[round(math,5) for math in [x["total_cpu"] for x in results]],flush=True)
        else:
            z,base=trial(i,0,True)
            for mode in [1,2]:
                data,x=trial(i,mode,True)
                assert x["whole_sha"]==base["whole_sha"] and x["work"]==base["work"] and z==data,(i,mode,x,base)
            # Audited time includes tracing and isn't performance evidence.
            del base["total_cpu"];del base["dense_s"]
            row=dict(id=i,reference=base);print(i,*base["work"].values(),flush=True)
        out.append(row)
        path.write_text(json.dumps(dict(timing=bool(args.lock),results=out,
                         binary_sha=sha((H/'fit').read_bytes())),indent=2,sort_keys=True)+'\n')
if __name__=='__main__':main()
