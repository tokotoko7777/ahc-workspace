from pathlib import Path
import argparse,hashlib,json,os,re,resource,subprocess,time,fcntl
from compare_locked import weights,mst
from matching_tape import tape
from official_equivalent import official_score
sha=lambda x:hashlib.sha256(x).hexdigest()
Here=Path(__file__).resolve().parent
def authoritative(entry,base:Path):
    p=base/entry["origin"]/entry["split"]/"in"/(entry["file"]+".txt")
    assert p.resolve().is_relative_to((base/entry["origin"]).resolve())
    raw=p.read_bytes()
    assert sha(raw)==entry["input_sha"]
    return raw,p
def replay(base,raw,mode,audit,profile):
    env={**os.environ,"AHC045_GROUPED_GRAD":str(mode),"AHC045_GRAD_AUDIT":str(int(audit)),"AHC045_GRAD_PROFILE":str(int(profile))}
    old=resource.getrusage(resource.RUSAGE_CHILDREN);begin=time.perf_counter()
    p=subprocess.run([base/"materials/tools/target/release/tester",Here/"engine"],input=raw,capture_output=True,env=env,timeout=120,check=True)
    wall=time.perf_counter()-begin;new=resource.getrusage(resource.RUSAGE_CHILDREN)
    cpu=new.ru_utime+new.ru_stime-old.ru_utime-old.ru_stime
    return p.stdout,p.stderr,cpu,wall
def validate(base,raw,stdout,stderr,receipt,audit,profile,path):
    score=official_score(raw,stdout);sz,d=weights(raw);q,group,road=tape(sz,stdout)
    official=re.findall(rb"^Score = (\d+)$",stderr,re.M)
    assert len(official)==1 and int(official[0])==score["score"]
    tmp=Here/"current.out";tmp.write_bytes(stdout)
    vis=subprocess.run([base/"materials/tools/target/release/vis",path,tmp],cwd=Here,check=True,capture_output=True,text=True,timeout=30)
    assert vis.stdout.strip()==f"Score = {score['score']}"
    qraw=re.findall(rb"^GRAD_REPLY (.*)$",stderr,re.M);out=[]
    if audit:
        assert len(qraw)==len(q)
        for i,l in enumerate(qraw):
            z=list(map(int,l.split()))
            assert z[0]==i+1
            n=z[1];part=tuple(z[2:2+n])
            assert part==q[i] and len(z)==2+n+2*(n-1)
            r=tuple(zip(z[2+n::2],z[3+n::2],strict=True))
            assert r==tuple(sorted(mst(part,d)))
            out.append((part,r))
    else:assert not qraw
    work=re.findall(rb"^GRAD_WORK (.*)$",stderr,re.M)
    w=[list(map(int,r.split())) for r in work]
    if audit or profile:assert w and sum(r[4] for r in w)>0
    p=re.findall(rb"^GRAD_CPU (.*)$",stderr,re.M)
    p=[list(map(int,r.split())) for r in p]
    if profile:assert len(p)==len(w) and [i[0] for i in p]==[i[0] for i in w]
    flow=re.findall(rb"^QFLOW (.*)$",stderr,re.M);assert len(flow)==1
    return {"out_sha":sha(stdout),"final_sha":sha(stdout.split(b"!\n",1)[1]),
            "official_receipt_sha":sha(repr(out).encode()),"query_sha":sha(repr(q).encode()),
            "group_sha":sha(repr(group).encode()),"forest_sha":sha(repr(road).encode()),
            "work":w,"flow":flow[0].decode(),"small_mst_not_canonical":score["small_nonoptimal"],
            "case_value":score["score"],"queries":len(q),"stage_profile":p}
def save_bytes(folder,name,data):
    (folder/name).write_bytes(data)
def main():
    p=argparse.ArgumentParser();p.add_argument("root",type=Path);p.add_argument("--cpu",type=int,default=7)
    p.add_argument("--only",type=int);p.add_argument("--profile-lock",type=Path)
    args=p.parse_args();D=args.root.resolve()
    os.sched_setaffinity(0,{args.cpu})
    locked=args.profile_lock is not None
    manifest_path=Here/"FROZEN8.json"
    manifest=json.loads(manifest_path.read_bytes())
    rows=[]
    seen=set();folder=Here/("profile_raw" if locked else "comparison_raw")
    folder.mkdir(exist_ok=True)
    for j,x in enumerate(manifest["cases"]):
        if args.only is not None and args.only!=j:continue
        raw,path=authoritative(x,D)
        canonical=sha(b" ".join(raw.split()))
        assert canonical not in seen;seen.add(canonical)
        active=[]
        order=([j%2,1-j%2] if locked else [0,1])
        def take():
            for a in order:
                out,err,cpu,wall=replay(D,raw,a,not locked,locked)
                save_bytes(folder,f"{x['name']}-{a}.out",out)
                save_bytes(folder,f"{x['name']}-{a}.stderr",err)
                z=validate(D,raw,out,err,x,not locked,locked,path)
                assert z["out_sha"]==x["archived_base_out_sha"],(x["name"],a,z["out_sha"],x["archived_base_out_sha"])
                assert z["final_sha"]==x["archived_base_final_sha"],(x["name"],a)
                assert z["case_value"]==x["archived_score"] and z["queries"]==x["archived_queries"],(x["name"],a)
                if locked:z.update(fixed_harness_cpu=cpu,fixed_harness_wall=wall)
                active.append((a,z,out))
        if locked:
            with args.profile_lock.open("r") as lk:
                inode=os.fstat(lk.fileno())
                assert (inode.st_dev,inode.st_ino)==(65040,1222241),(inode.st_dev,inode.st_ino)
                fcntl.flock(lk,fcntl.LOCK_EX)
                take()
        else:take()
        h,g=sorted(active);ref,a=h[1],g[1]
        for k in ref:
            if k not in {"fixed_harness_cpu","fixed_harness_wall","stage_profile"}:assert ref[k]==a[k],(x["name"],k)
        assert h[2]==g[2]
        row=dict(name=x["name"],input_sha=x["input_sha"],canonical_whitespace_sha=canonical,
                 modes=[ref,a],archived_unchanged=True)
        rows.append(row)
        print(x["name"],a["queries"],sum(w[4] for w in a["work"]),a["out_sha"][:14],
              "fixed-profile" if locked else "same replies, work and full forest",flush=True)
        fn="PROFILE" if locked else "AUDIT"
        if args.only is not None:fn+=f"_{args.only}"
        (Here/(fn+".json")).write_text(json.dumps({"selected":len(rows),"engine_sha":sha((Here/"engine").read_bytes()),
                 "manifest_sha":sha(manifest_path.read_bytes()),"logical_tick_us":89,"particle_limit":32,
                 "profile":locked,"results":rows},indent=2,sort_keys=True)+"\n")
if __name__=="__main__":main()
