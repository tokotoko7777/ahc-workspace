#!/usr/bin/env python3
from pathlib import Path
import csv,re,subprocess,sys,time,hashlib,json,os
root=Path(sys.argv[1]).resolve()
vis=Path(sys.argv[2]).resolve()
standalone=root/"build"/"solver"
sys.path.insert(0,str(Path(sys.argv[3]).resolve()))
from benchmark import replay
H=lambda buf:hashlib.sha256(buf).hexdigest()
files=root/"run"/"pilot-output"
files.mkdir(exist_ok=False)
data=list(csv.DictReader((root/"run"/"manifests.csv").open()))
tokens="reported_arm slack_from_code rail_ms eligible_code replace_tail pre_score pre_hash masks certified pair_jobs complete_jobs changed_jobs certified_gain repair_us".split()
diag="score area h v d n min_slack mean_slack cols unchanged_vertical_days regimes_actual group_sha256".split()
field=list(data[0])+["arm","order","wall_ns","output_sha",*tokens,*diag,"validation"]
any_bad=False
with (files/"stats.csv").open("w",buffering=1) as f:
    w=csv.DictWriter(f,fieldnames=field,lineterminator="\n");w.writeheader()
    for i,r in enumerate(data):
        name=r["group"]+"/"+r["id"]
        inp=root/"run"/"cases"/r["group"]/"in"/(r["id"]+".txt")
        raw=inp.read_bytes()
        assert H(raw)==r["sha"]
        for order,arm in enumerate(((0,1,3,2),(1,2,0,3),(2,3,1,0),(3,0,2,1))[i%4]):
            p=files/(name.replace("/","-")+f".{arm}")
            record=r|dict(arm=arm,order=order)
            tick=time.perf_counter_ns()
            try:
                q=subprocess.run([standalone,str(arm)],input=raw,capture_output=True,timeout=3.2)
                record["wall_ns"]=time.perf_counter_ns()-tick
                p.write_bytes(q.stdout)
                (p.with_suffix(p.suffix+".log")).write_bytes(q.stderr)
                assert q.returncode==0,(q.returncode,q.stderr.decode(errors="replace"))
                vals=q.stderr.split()
                assert vals[0]==b"CERT"
                record.update(zip(tokens,map(int,vals[1:]),strict=True))
                judge=subprocess.run([vis,inp,p],cwd=files,check=True,capture_output=True,timeout=6)
                m=re.search(rb"Score = (\d+)",judge.stdout+judge.stderr)
                z=replay(raw,q.stdout)
                assert m and int(m[1])==z["score"]
                record.update(z,output_sha=H(q.stdout))
                assert record["reported_arm"]==arm
                eps=int(r["eligible"])
                assert record["slack_from_code"]==z["min_slack"]==int(r["slack"])
                assert record["eligible_code"]==eps
                assert record["replace_tail"]==eps*int(arm>=2)
                if eps and arm>=2:
                    assert record["rail_ms"]==53 and record["pre_hash"]>0
                    assert record["pre_score"]-(record["certified_gain"] if arm==2 else 0)==z["score"]
                else:assert not record["changed_jobs"] and not record["certified_gain"]
                record["validation"]="official+independent"
            except Exception as e:
                any_bad=True
                record.setdefault("wall_ns",time.perf_counter_ns()-tick)
                record["validation"]=repr(e)
            w.writerow(record)
            print(name,arm,record.get("score","invalid"),round(record["wall_ns"]/1e9,5),
                  record.get("certified_gain",""),record["validation"],flush=True)
sys.exit(int(any_bad))
