#!/usr/bin/env python3
from pathlib import Path
import csv,re,hashlib,time,subprocess,sys
from replay import board,decode,traced,audit
repo=Path(sys.argv[1]).resolve()
mode=sys.argv[2]
bin=repo/"build";root=repo/"run"
H=lambda x:hashlib.sha256(x).hexdigest()
vis=bin/"vis"
out=root/mode;out.mkdir(exist_ok=False)
manifest=list(csv.DictReader((root/"manifest.csv").open()))
def verify(p,output,m):
    raw=(p.read_bytes());b=board(raw)
    r=subprocess.run([vis,p,output,"--no-vis"],check=True,capture_output=True,timeout=5)
    score=re.fullmatch(rb"Score = (\d+)\s*",r.stdout)
    data=output.read_bytes()
    ans=decode(data)
    s,e=traced(b,ans)
    assert not any(s[-1][0]) and int(score[1])==len(ans)==m
    return b,ans,s,e,H(data)
rows=[]
for r in manifest:
    name=r["kind"]+"-"+r["file"];p=root/"fresh"/r["kind"]/"in"/(r["file"]+".txt")
    assert H(p.read_bytes())==r["sha"]
    if mode=="reference":
        begin=time.perf_counter_ns()
        a=subprocess.run([bin/"incumbent"],input=p.read_bytes(),check=True,capture_output=True,timeout=2)
        dur=time.perf_counter_ns()-begin
        w=out/(name+".out");w.write_bytes(a.stdout);(out/(name+".log")).write_bytes(a.stderr)
        answer=decode(a.stdout)
        b,ans,s,e,sha=verify(p,w,len(answer))
        rows.append(r|dict(old=len(ans),old_output_sha=sha,acquisition_ns=dur))
        print(name,len(ans),dur,flush=True)
    else:
        assert mode=="fixed"
        old=root/"reference"/(name+".out")
        oldscore=len(decode(old.read_bytes()))
        b,baseline,ot,oe,sha0=verify(p,old,oldscore)
        data=subprocess.run([bin/"probe",p,old,out/name],check=True,capture_output=True,timeout=15).stdout
        (out/(name+".log")).write_bytes(data)
        cols="old runs scopes potential offered valid certified bfs states edges cpu_us".split()
        tal={};ep=[[]for _ in range(4)];rs=[[]for _ in range(4)]
        for l in data.splitlines():
            tag,*v=l.split()
            if tag==b"INFO":info=dict(zip(cols,map(int,v),strict=True))
            elif tag==b"ARM":
                q=dict(zip("cap gain moves episodes improve old_begin old_end selected_ep selected_runs".split(),map(int,v),strict=True))
                tal[q["cap"]]=q
            else:
                a,*p2=map(int,v)
                assert len(p2)==7 and tag in (b"E",b"R")
                (ep if tag==b"E"else rs)[a].append(tuple(p2))
        for a in range(4):
            q=tal[a];w=out/(name+"."+str(a))
            assert len(ep[a])==q["selected_ep"] and len(rs[a])==q["selected_runs"]
            _,now,nt,ne,sha=verify(p,w,q["moves"])
            boost,three=audit(b,baseline,now,ot,nt,oe,ne,ep[a],rs[a])
            assert oldscore-len(now)==q["gain"]>=0 and oldscore==info["old"]
            rows.append(r|info|q|dict(old_output_sha=sha0,output_sha=sha,boosted_services=boost,three_selection=three))
        print(name,oldscore,[tal[a]["moves"] for a in range(4)],info,flush=True)
with (out/(mode+".csv")).open("w")as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator="\n");w.writeheader();w.writerows(rows)
