#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,re,subprocess,sys,time,os
from replay import replay
root=Path(sys.argv[1]).resolve()
tools=Path(sys.argv[2]).resolve()
mode=sys.argv[3]
n=root/"data"
rows=list(csv.DictReader((n/"manifest.csv").open()))
H=lambda a:hashlib.sha256(a).hexdigest()
def check(inp,p,working):
    data=inp.read_bytes()
    out=p.read_bytes()
    score,area,early,planted=replay(data,out)
    rust=subprocess.run([tools/"vis",inp,p],check=True,capture_output=True,cwd=working,timeout=6)
    result=re.search(rb"Score = (\d+)",rust.stdout+rust.stderr)
    assert result and int(result[1])==score==25*area,(inp,p,score,rust.stdout,rust.stderr)
    return dict(sha_out=H(out),score=score,area=area,early=early,planted=planted)
if mode=="capture":
    parent=Path(sys.argv[4]).resolve()
    assert H(parent.read_bytes())=="2f9c792db421547780bb34c6986b7213f3b49cf68093894db8167479ac13e85a"
    out=root/"run"/"reference";out.mkdir(exist_ok=False)
    book=[]
    for r in rows:
        k=r["case"]; f=n/"fresh"/"in"/(k+".txt")
        x=f.read_bytes();assert H(x)==r["sha"]
        before=time.perf_counter_ns()
        q=subprocess.run([parent],input=x,capture_output=True,check=True,timeout=2.5)
        duration=time.perf_counter_ns()-before
        p=out/(k+".out");p.write_bytes(q.stdout)
        (out/(k+".log")).write_bytes(q.stderr)
        z=check(f,p,out)
        book.append(r|z|dict(acquisition_ns=duration))
        print(k,z["score"],flush=True)
    with (out/"reference.csv").open("w")as f:
        a=csv.DictWriter(f,fieldnames=list(book[0]),lineterminator="\n");a.writeheader();a.writerows(book)
else:
    assert mode=="fixed"
    src=root/"run"/"reference";out=root/"run"/"fixed";out.mkdir(exist_ok=False)
    cols="arm gain solved capped iter states peak pos selected installed switched installed_early cpu_us".split()
    refs=list(csv.DictReader((src/"reference.csv").open()))
    rec=[]
    for r in refs:
        k=r["case"]; f=n/"fresh"/"in"/(k+".txt"); old=src/(k+".out")
        assert H(f.read_bytes())==r["sha"] and H(old.read_bytes())==r["sha_out"]
        q=subprocess.run([root/"build"/"probe",f,old,out/k],check=True,capture_output=True,timeout=40)
        (out/(k+".log")).write_bytes(q.stdout)
        ex=q.stdout.decode().splitlines()
        assert len(ex)==5
        tag,*v=ex[0].split();assert tag=="INFO"
        main=dict(zip("jobs extra_jobs old_units shared_us extra_shared_us process_us".split(),map(int,v),strict=True))
        assert main["old_units"]==int(r["area"])
        values=[]
        for row in ex[1:]:
            tag,*v=row.split();assert tag=="ARM"
            col=dict(zip(cols,map(int,v),strict=True))
            p=out/(k+"."+str(col["arm"]))
            z=check(f,p,out)
            assert z["area"]==int(r["area"])+col["gain"]
            values.append(z["score"])
            rec.append(r|main|col|{"new_"+key:v for key,v in z.items()})
        print(k,r["d"],r["score"],values,main,flush=True)
    with (out/"fixed.csv").open("w")as f:
        a=csv.DictWriter(f,fieldnames=list(rec[0]),lineterminator="\n");a.writeheader();a.writerows(rec)
