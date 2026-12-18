"""No solver and no generated seed: fixed recombination on two old legal tapes."""
from pathlib import Path
import csv
import fcntl
import hashlib
import json
import os
import re
import subprocess
import time
from replay import replay

D=Path("run/dev3")
S=Path("run/v13-phase-stock-equal-old8")
R=Path("run/v15-multicut-old8")
P=Path("stage/ahc023-v15-multicut-protocol")
B=Path("run/profile-multicut-tape-splices")
V=Path("run/native/exact-target/release/vis").resolve()
L=Path("../ahc-research-recovery-20261217/benchmark.lock")
CSV=Path("pub/v15-multicut-old8.csv")
SOURCE=Path("src/profile_multicut_tape_splices.cpp")
LABELS=("projection","skeleton","strict","repair")
CLI="71346accd2bed747b9317b4bc3e499d6d4d3457324309d48a5cee87d091ec9c4"
H=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()

assert os.sched_getaffinity(0)=={8}
assert H(V)==CLI
assert (P/"BINARY-PIN").read_text().split()[0]==H(B)
subprocess.run(["sha256sum","--quiet","-c","SHA256SUMS"],cwd=P,check=True)
for f in P.glob("*.cpp"):
    assert H(f)==H(Path("src")/f.name)
for f in P.glob("*.hpp"):
    assert H(f)==H(Path("src")/f.name)
assert H(P/Path(__file__).name)==H(Path(__file__))
I=json.loads((D/"manifest.json").read_text())[:8]
assert [x["file"] for x in I]==[f"{i:04d}" for i in range(8)]
assert not CSV.exists()
R.mkdir(exist_ok=False)
o=[]
with L.open("rb") as lock:
    st=os.fstat(lock.fileno())
    assert (st.st_dev,st.st_ino)==(65040,1222241)
    for x in I:
        name=x["file"]
        p=(D/(name+".txt")).resolve()
        raw=p.read_bytes()
        bases=[];tapes=[]
        for rep in range(2):
            q=S/name/f"{rep}-1"
            tape=(q/"out.txt").resolve()
            b=json.loads((q/"RESULT.json").read_text())
            assert b["role"]==1 and b["rep"]==rep
            assert b["input_sha"]==x["input_sha"]==H(p) and b["out_sha256"]==H(tape)
            assert replay(raw,tape.read_bytes())[0]==b["score"]
            bases.append(b);tapes.append(tape)
        final=(R/name).resolve()
        final.mkdir()
        (final/"STARTED.json").write_text(json.dumps({"input_sha":H(p),"tapes":[H(t) for t in tapes],"profile_binary":H(B),"plan":H(P/"SHA256SUMS")},indent=2,sort_keys=True)+"\n")
        fcntl.flock(lock,fcntl.LOCK_EX)
        try:
            run=subprocess.run([B,*tapes,final],input=raw,capture_output=True,timeout=30)
            (final/"profile.stderr").write_bytes(run.stderr)
            assert run.returncode==0 and not run.stdout
            profile={k.decode():int(d) for k,d in re.findall(rb"([a-z0-9_]+)=(-?\d+)",run.stderr)}
            assert [profile["old0"]*25,profile["old1"]*25]==[b["score"] for b in bases]
            assert all(profile[f"legal{i}"]+profile[f"cap{i}"]==2*profile["cut_count"] for i in (0,1))
            score={};sha={};judge_sha={}
            for label in LABELS:
                answer=final/(label+".txt")
                sc,*_=replay(raw,answer.read_bytes())
                judged=subprocess.run([V,p,answer],cwd=final,capture_output=True,check=True,timeout=10)
                assert judged.stdout==f"Score = {sc}\n".encode()
                att=final/(label+".official.txt")
                att.write_bytes(judged.stdout)
                judge_sha[label]=H(att)
                score[label]=sc;sha[label]=H(answer)
        finally:
            fcntl.flock(lock,fcntl.LOCK_UN)
        orig=max(b["score"] for b in bases)
        for label in ("projection","skeleton"):
            assert score[label]==max(profile[label+"0"],profile[label+"1"])*25>=orig
        assert orig<=max(score["projection"],score["skeleton"])<=score["strict"]<=score["repair"]
        assert [score[k] for k in ("strict","repair")]==[25*profile[k] for k in ("strict","repair")]
        rec=dict(file=name,d=x["d"],input_sha=x["input_sha"],old_better_score=orig,
                 old_tape0_sha=bases[0]["out_sha256"],old_tape1_sha=bases[1]["out_sha256"],
                 **{f"official_score_{k}":v for k,v in score.items()},
                 **{f"tape_sha_{k}":v for k,v in sha.items()},
                 **{f"official_receipt_sha_{k}":v for k,v in judge_sha.items()},**profile)
        (final/"RESULT.json").write_text(json.dumps(rec,indent=2,sort_keys=True)+"\n")
        o.append(rec)
        print(name,x["d"],profile["cut_count"],[score[k]-orig for k in LABELS],flush=True)
        time.sleep(.05)
with CSV.open("x",newline="") as handle:
    writer=csv.DictWriter(handle,list(o[0]),lineterminator="\n")
    writer.writeheader();writer.writerows(o)
orig=sum(x["old_better_score"] for x in o)
strong=sum(max(x["official_score_projection"],x["official_score_skeleton"]) for x in o)
report={}
for label in LABELS:
    d=[x[f"official_score_{label}"]-x["old_better_score"] for x in o]
    e=[x[f"official_score_{label}"]-max(x["official_score_projection"],x["official_score_skeleton"]) for x in o]
    report[label]=dict(score=orig+sum(d),gain_original=sum(d),gain_strong=sum(e),maximum=max(e),
        percent_original=100*sum(d)/orig,improved_original=sum(v>0 for v in d),improved_strong=sum(v>0 for v in e),
        deltas_original=d,deltas_strong=e)
for i,k in enumerate(("full","skeleton_calendar")):
    keys=("strict","legal","cap","positive","strong","open","bridges","false_stock_win","duplicate_stock_sum")
    report[k]={x:sum(t[f"{x}{i}"] for t in o) for x in keys}
    report[k]["duplicate_stock_max"]=max(t[f"duplicate_stock_max{i}"] for t in o)
report.update(original_max=orig,no_splice_strong=strong,single_cut_strength=sum(x["cut_count"] for x in o),
    official_independent=len(o)*len(LABELS),untimed_diagnostic=True,no_new_seeds=True,
    source=H(SOURCE),binary=H(B),preregistered_plan=H(P/"SHA256SUMS"),official=H(V))
(R/"SUMMARY.json").write_text(json.dumps(report,indent=2,sort_keys=True)+"\n")
print(json.dumps(report,indent=2))
