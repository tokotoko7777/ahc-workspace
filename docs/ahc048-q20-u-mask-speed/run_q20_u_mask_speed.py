#!/usr/bin/env python3
"""Pre-registered fixed artificial microbench. Never invokes official tools."""
import argparse
from fractions import Fraction as F
import fcntl
from hashlib import sha256
import json
from pathlib import Path
import os
import statistics
import subprocess

SAFETY="fc1ba3687b124dcb27afbd305ded21d85d53e09371b77060f28bbb7efbf8264f"
MIXED="3dfdb7341fef16672c27f0aeaa168685a3a6391efb34edc8489698b618525bbc"
FIXTURES=("saved6","shape1000")
PHASES=("construction","connectivity","pipeline")
REPS={"saved6":(128,16,8),"shape1000":(128,2,2)}
BLOCKS=("ABBA","BAAB","ABBA","BAAB")
LOCK_FD=9
PREP_LIMIT=30
MEASURE_LIMIT=90


def sha(b):return sha256(b).hexdigest()
def dump(x):return (json.dumps(x,indent=2,sort_keys=True)+"\n").encode("utf-8")


def lock(devino):
    a=os.fstat(LOCK_FD)
    actual=f"{a.st_dev}:{a.st_ino}"
    assert actual==devino,(actual,devino)
    # The same inherited open file description as the outer shell.
    fcntl.flock(LOCK_FD,fcntl.LOCK_EX|fcntl.LOCK_NB)
    assert os.sched_getaffinity(0)=={6}


def launch(stem,exe,argv,limit):
    with stem.with_suffix(".argv").open("xb") as f:
        f.write(dump([str(exe),*map(str,argv)]))
    status={}
    try:
        r=subprocess.run([str(exe),*map(str,argv)],capture_output=True,timeout=limit)
    except subprocess.TimeoutExpired as e:
        stem.with_suffix(".stdout").write_bytes(e.stdout or b"")
        stem.with_suffix(".stderr").write_bytes(e.stderr or b"")
        status.update(timeout=limit,success=False)
        stem.with_suffix(".status").write_bytes(dump(status))
        raise
    stem.with_suffix(".stdout").write_bytes(r.stdout)
    stem.with_suffix(".stderr").write_bytes(r.stderr)
    status.update(exit=r.returncode,success=r.returncode==0)
    stem.with_suffix(".status").write_bytes(dump(status))
    if r.returncode!=0:raise SystemExit(f"{stem.name} stopped; original log retained")
    return r.stdout


def values(tokens):
    d={}
    for field in tokens:
        k,s=field.split("=",1)
        assert k not in d
        try:d[k]=int(s)
        except ValueError:d[k]=s
    return d


def fixtures(raw,outdir):
    rr=raw.decode("ascii").splitlines()
    assert len(rr)==3 and rr[-1]=="PREPARED no_clock=1 official=0"
    data={}
    for name,line in zip(FIXTURES,rr):
        fmt,n,*tail=line.split()
        assert (fmt,n)==("FIX",name)
        q=values(tail)
        assert q["O"]==q["H"]+q["V"]+q["W"]
        assert 0<=q["W"]<=q["O"]<=q["T"]
        wi=(outdir/(name+".in")).read_bytes()
        wo=(outdir/(name+".out")).read_bytes()
        d=14695981039346656037
        for c in wo:
            d=((d^c)*1099511628211)&((1<<64)-1)
        assert q["raw_fnv"]==d
        if name=="saved6":
            assert (q["K"],q["H"],q["T"],q["O"],q["V"],q["W"])==(4,6,1000,74,8,60)
            assert sha(wo)==MIXED
        else:
            assert (q["K"],q["H"],q["T"])==(7,1000,16000)
            assert q["O"]<=6485  # Structural upper bound, not a benchmark outcome.
        data[name]=dict(input_sha256=sha(wi),output_sha256=sha(wo),baseline=q)
        if name=="shape1000":data[name]["recipe_sha256"]=sha((outdir/(name+".recipe")).read_bytes())
    return data


def summary(raw,ref):
    ls=iter(raw.decode("ascii").splitlines())
    for n in FIXTURES:
        tag,key,*tail=next(ls).split()
        assert (tag,key)==("FIX",n)
        assert values(tail)==ref[n]["baseline"]
    all_blocks=[];warm=[]
    for n in FIXTURES:
        for j,z in enumerate(PHASES):
            rr=REPS[n][j]
            for i,a in enumerate("AB"):
                tag,key,w,arm,*tail=next(ls).split()
                assert (tag,key,w,arm)==("WARM",n,z,a)
                d=values(tail)
                assert (d["block"],d["order"],d["R"],d["ok"],d["wall_ns"],d["thread_ns"])==(-1,i,1,1,-1,-1)
                warm.append(dict(fixture=n,phase=z,arm=a,**d))
            assert warm[-2]["checksum"]==warm[-1]["checksum"]
            for b, seq in enumerate(BLOCKS):
                ids=set()
                ss=[]
                for h,a in enumerate(seq):
                    tag,key,w,arm,*rest=next(ls).split()
                    assert (tag,key,w,arm)==("ROW",n,z,a)
                    d=values(rest)
                    assert (d["block"],d["order"],d["R"],d["ok"])==(b,h,rr,1)
                    assert d["wall_ns"]>0 and d["thread_ns"]>0
                    ss.append(dict(arm=a,**d));ids.add(d["checksum"])
                assert len(ids)==1
                all_blocks.append(dict(fixture=n,phase=z,block=b,order=seq,rows=ss))
    assert next(ls)=="FINISHED groups=6 rows=96 warm=12 artificial_only=1 official=0"
    assert next(ls,None) is None and len(warm)==12 and len(all_blocks)==24
    groups=[]
    for n in FIXTURES:
        for p in PHASES:
            bs=[b for b in all_blocks if b["fixture"]==n and b["phase"]==p]
            assert len(bs)==4
            ratios={}
            for t in ("wall_ns","thread_ns"):
                rs=[F(sum(s[t] for s in b["rows"] if s["arm"]=="B"),
                      sum(s[t] for s in b["rows"] if s["arm"]=="A")) for b in bs]
                ratios[t]=dict(ratios=[str(r) for r in rs],median=str(statistics.median(rs)),
                               minima=str(min(rs)),maxima=str(max(rs)),
                               B_smaller=sum(r<1 for r in rs))
            groups.append(dict(fixture=n,phase=p,ratio_B_over_A=ratios))
    # An interpretation of these fixed artificial measurements only.
    def paired_support(phase):
        g=[x for x in groups if x["phase"]==phase]
        return all(F(p["median"])<1 and p["B_smaller"]>=3
                   for x in g for p in x["ratio_B_over_A"].values())
    interpretation=("fixed_pipeline_signal" if paired_support("pipeline") else
                    "fixed_connectivity_only" if paired_support("connectivity") else "inconclusive")
    return dict(interpretation=interpretation,groups=groups,blocks=all_blocks,warm=warm,
                no_deployment=True,no_official=True,no_natural=True)


def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("binary",type=Path)
    ap.add_argument("prior_safety_out",type=Path)
    ap.add_argument("out",type=Path)
    ap.add_argument("--lock-devino",required=True)
    a=ap.parse_args()
    lock(a.lock_devino)
    exe=a.binary.resolve()
    dst=a.out.resolve()
    dst.mkdir()
    pre=dict(clocked_scope="same processor, artificial fixed work",binary_sha256=sha(exe.read_bytes()),
             fixtures=FIXTURES,phases=PHASES,repetitions=REPS,blocks=BLOCKS,cpu_affinity=6,
             warmups_per_arm_per_phase_and_fixture=1,outer_abort=[PREP_LIMIT,MEASURE_LIMIT])
    (dst/"plan.json").write_bytes(dump(pre))
    src=a.prior_safety_out.read_bytes()
    assert sha(src)==SAFETY
    six=src.split(b"BOARD ok complete ",1)[1].split(b"\n",1)[1].removesuffix(b"END ok\n")
    assert sha(six)==MIXED
    saved=dst/"saved-mixed6.out";saved.write_bytes(six)
    sealed=dst/"sealed-fixtures";sealed.mkdir()
    raw=launch(dst/"prepare",exe,["prepare",saved,sealed],PREP_LIMIT)
    ledger=fixtures(raw,sealed)
    doc=dump(ledger)
    (dst/"sealed-fixtures.json").write_bytes(doc)
    (dst/"sealed-fixtures.sha256").write_text(sha(doc)+"\n")
    raw=launch(dst/"clock",exe,["fixed-timing",sealed],MEASURE_LIMIT)
    for n,fields in ledger.items():
        assert sha((sealed/(n+".in")).read_bytes())==fields["input_sha256"]
        assert sha((sealed/(n+".out")).read_bytes())==fields["output_sha256"]
        if n=="shape1000":assert sha((sealed/(n+".recipe")).read_bytes())==fields["recipe_sha256"]
    data=summary(raw,ledger)
    data["fixture_seal_sha256"]=sha(doc)
    (dst/"benchmark-readback.json").write_bytes(dump(data))
    print(json.dumps(dict(rows=96,warm=12,interpretation=data["interpretation"],deployed=0),sort_keys=True))


if __name__=="__main__":
    main()
