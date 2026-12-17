#!/usr/bin/env python3
"""One Q1 count diagnostic on saved stdout, never a solve or a new output."""
import argparse
import bisect
import csv
import fcntl
from hashlib import sha256
import json
import os
from pathlib import Path
import subprocess
import time

HERE=Path(__file__).resolve().parent
WORKSPACE=HERE.parents[3]
GROUP=WORKSPACE/"ahc056_q1_existing24_diagnostic_20261217"
RUN=GROUP/"count_once"
LOCK=Path("/workspace/shared/ahc-matched-benchmark.lock")
ONCE=LOCK.with_name("ahc056-frozen24-q1-count-only.once")
OLD_STAGE=WORKSPACE/"ahc056_two_window_sealed_capture_20261217/natural24-structural"
SEED_STAGE=WORKSPACE/"ahc056_two_window_natural24_frozen_20261217"
SEALED=SEED_STAGE/"checkpoints/publish-git/ahc056-two-window-natural24-inputs-frozen"
STATIC=WORKSPACE/"ahc056_q1_suffix_static_20261217/checkpoints/publish-git/ahc056-q1-suffix-static"
TESTED=WORKSPACE/"ahc056_q1_suffix_synthetic_20261217/checkpoints/publish-git/ahc056-q1-suffix-synthetic"
SEAL="a60667d1078d6bfbe5ba4598076815f98601955207aa8fd03cf94bb3bea47cc6"
OLD_HASH="f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d"
STATIC_HASH="8bf438d96ed07b554e49226ab5214a652fc285ca1e61416c5589874ade57f398"
TESTED_HASH="fc1965c3ff481afa241f0f48601115c4787820fc3426bfa51e7b0f16430eb7d8"
INPUT_HASH="5ff83563bb6a0d3e51a71213e4351fefb62ac7e1e52f1ac5a4239aebee706566"
INPUT_JOINED="61cd30d296c84fc99e57d937d82a4e1b2bedf12e6e7753b01986f51cd8af6fe2"
RAW_HASH="21219dcb744c7ccfb713468c562eaf1ed06a37adc8e3f18a5bec9b090daa3ff1"
PARENT_BOUNDARY="3a76efe35ea0d475fa895642eb00ee9a89c16b39218c64b973de09ad0859c383"
HEADER="4e76b780bd077eb2517808565fab4f6fcd5f83a7baaa3572f380401786d11d63"
ENDPOINT="22ec0a09505da93819131529d590ab6cfc4fea02c0f9494acc5b29511973d811"
DIRS="UDLRS"


def req(test,message):
    if not test:raise ValueError(message)


def digest(path):
    return sha256(Path(path).read_bytes()).hexdigest()


def read_json(path):
    return json.loads(Path(path).read_text())


def rows(path):
    with Path(path).open(newline="") as f:return list(csv.DictReader(f))


def manifest(folder,h):
    f=folder/"SHA256SUMS"
    req(digest(f)==h,"manifest identity")
    source={}
    for line in f.read_text().splitlines():
        sha,name=line.split(maxsplit=1)
        p=Path(name)
        req(p.is_relative_to(".") and ".." not in p.parts and p not in source,"manifest path")
        req(digest(folder/p)==sha,"source artifact SHA")
        source[p]=sha
    return source


def preflight():
    req(digest(SEED_STAGE/"capture"/"SEAL.json")==SEAL,"input seal")
    req(digest(SEALED/"INPUT_MANIFEST.csv")==INPUT_HASH,"frozen inputs table")
    req(digest(OLD_STAGE/"RESULTS_SHA256.json")==RAW_HASH,"frozen old raw manifest")
    req(digest(OLD_STAGE/"PARENT_CAPTURE_BOUNDARY.json")==PARENT_BOUNDARY,"all-parent boundary")
    ms=manifest(STATIC,STATIC_HASH)
    mt=manifest(TESTED,TESTED_HASH)
    req(ms[Path("q1_suffix.hpp")]==HEADER and ms[Path("q1_endpoint.cpp")]==ENDPOINT,"code SHA")
    req(len(ms)==11 and len(mt)==7,"published entry count")
    previous=read_json(OLD_STAGE/"RESULTS_SHA256.json")
    req(len(previous)==209,"old payload count")
    for name,h in previous.items():
        p=Path(name)
        req(p.is_relative_to(".") and ".." not in p.parts and digest(OLD_STAGE/p)==h,"old readback SHA")
    inputs=rows(SEALED/"INPUT_MANIFEST.csv")
    old=read_json(OLD_STAGE/"CASE_ROWS.json")
    boundary=read_json(OLD_STAGE/"PARENT_CAPTURE_BOUNDARY.json")
    all_old=boundary["baseline_phase"]
    req(len(inputs)==len(old)==len(all_old)==24 and boundary["seal"]==SEAL,"full denominator")
    joined=sha256()
    cases=[]
    for i,(x,y,z) in enumerate(zip(inputs,old,all_old)):
        name=f"{i:04d}"
        p=SEALED/"inputs"/(name+".txt")
        old_path=OLD_STAGE/"captures"/name/"incumbent.out"
        structured=OLD_STAGE/"captures"/name/"structure.json"
        verifier=OLD_STAGE/"captures"/name/"verification.json"
        xh=x["input_sha256"]
        req(int(x["index"])==y["cohort_index"]==z["cohort_index"]==i and x["file"]==name,"case order")
        req(int(x["seed"])==y["seed"]==z["seed"],"case seed")
        req(digest(p)==xh==y["input_sha256"]==z["input_sha256"]==digest(OLD_STAGE/"inputs"/(name+".txt")),"input SHA")
        req(digest(old_path)==y["parent_sha256"]==z["parent_sha256"],"old stdout SHA")
        req(digest(structured)==y["structure_sha256"] and digest(verifier)==y["verification_sha256"],"old trace/witness SHA")
        req(y["case_status"]=="verified_shortest" and y["replay_status"]=="shortest" and
            y["verifier_status"]==read_json(verifier)["status"]=="all_positives_match","old trace legal shortest")
        req(int(x["X"])==y["X"],"old X seal")
        joined.update(p.read_bytes())
        cases.append(dict(index=i,seed=y["seed"],name=name,X=y["X"],old_C=y["C"],old_Q=y["Q"],
                          input_sha=xh,old_stdout_sha=y["parent_sha256"],trace_sha=y["structure_sha256"]))
    req(joined.hexdigest()==INPUT_JOINED,"input aggregate")
    return cases


def z_reverse_min(w):
    r=w[::-1];zx=[0]*len(r)
    left=right=0
    for i in range(1,len(r)):
        if i<right:zx[i]=min(right-i,zx[i-left])
        while i+zx[i]<len(r) and r[zx[i]]==r[i+zx[i]]:zx[i]+=1
        if i+zx[i]>right:left,right=i,i+zx[i]
    return max(1,len(r)-max(zx,default=0))


def independent(case):
    trace=read_json(OLD_STAGE/"captures"/case["name"]/"structure.json")
    req(trace["X"]==len(trace["trace"])==case["X"] and trace["replay_status"]=="shortest","physical moves")
    per=[""]*(trace["N"]**2)
    chunks=[[] for _ in per]
    for i,e in enumerate(trace["trace"]):
        t,p,p1,c,q,a,s,d,k,k1=e
        req(t==i and 0<=p<len(per) and p!=p1 and 0<=d<4,"trace event")
        chunks[p].append(DIRS[d])
    words=["".join(lst) for lst in chunks]
    tails=sorted({w[i:] for w in words for i in range(len(w))})
    leaves=sum(i+1==len(tails) or not tails[i+1].startswith(w) for i,w in enumerate(tails))
    lower=max(1,len(set("".join(words))),*(z_reverse_min(w) for w in words))
    req(lower<=max(1,leaves),"lower bound failure")
    return max(1,leaves),lower


def make_receipt():
    return {"seal":SEAL,"input_manifest":INPUT_HASH,"input_joined":INPUT_JOINED,"parent_boundary":PARENT_BOUNDARY,
            "old_raw_manifest":RAW_HASH,"known_old_source":OLD_HASH,"static_manifest":STATIC_HASH,
            "independent_artificial_manifest":TESTED_HASH,"thresholds":"negative strictly; no adoption",
            "sources":{"count_frozen_once.py":digest(HERE/"count_frozen_once.py"),
                       "PREDECLARED.md":digest(HERE/"PREDECLARED.md")},
            "cases":preflight()}


def write_json(path,v):
    with path.open("x") as f:json.dump(v,f,sort_keys=True,indent=2);f.write("\n")


def evaluate(receipt_sha):
    req(digest(HERE/"PREDECLARED_ASSETS.json")==receipt_sha,"preflight SHA")
    proposed=read_json(HERE/"PREDECLARED_ASSETS.json")
    req(make_receipt()==proposed,"predeclared sources/inputs changed")
    with LOCK.open("rb") as hold:
        fcntl.flock(hold,fcntl.LOCK_EX|fcntl.LOCK_NB)
        req(8 in os.sched_getaffinity(0),"CPU8 unavailable")
        req(not RUN.exists(),"count run directory already exists")
        with ONCE.open("x") as f:f.write(f"known24 count only, seal {SEAL}\n")
        os.sched_setaffinity(0,{8})
        print("count-only lock held, once marker created",flush=True)
        RUN.mkdir(exist_ok=False)
        started=time.monotonic()
        out=[]
        for case in proposed["cases"]:
            out.append(dict(case,old_cost=case["old_C"]+case["old_Q"],status="not_run"))
        stop_reason=None
        try:
            # Same bytes as the checked static bundle. Nothing compiles or runs incumbent/candidate source.
            old_source=(STATIC/"q1_endpoint.cpp").read_text().splitlines(keepends=True)
            single=("#pragma GCC optimize(\"O3\")\n"+(STATIC/"q1_suffix.hpp").read_text()+"\n"+
                    "".join(s for s in old_source if s.strip() not in (
                        '#pragma GCC optimize("O3")','#include "q1_suffix.hpp"')))
            (RUN/"count.cpp").write_text(single)
            with (RUN/"compile.stdout").open("xb") as so,(RUN/"compile.stderr").open("xb") as se:
                subprocess.run(["g++","-std=gnu++23",RUN/"count.cpp","-o",RUN/"q1-diagnostic"],
                               stdin=subprocess.DEVNULL,stdout=so,stderr=se,timeout=25,check=True)
            write_json(RUN/"CODE_EVIDENCE.json",{"standalone_source":digest(RUN/"count.cpp"),
                       "diagnostic_binary":digest(RUN/"q1-diagnostic"),"old_invocations":0,
                       "solver_outputs_constructed":0,"mode":"--count","cpu_pin":[8],"preflight_sha":receipt_sha})
            for row in out:
                try:
                    remain=45-(time.monotonic()-started)
                    req(remain>0,"shared safety budget")
                    name=row["name"]
                    source=SEALED/"inputs"/(name+".txt")
                    saved=OLD_STAGE/"captures"/name/"incumbent.out"
                    req(digest(source)==row["input_sha"] and digest(saved)==row["old_stdout_sha"],"case changed")
                    dst=RUN/(name+".count.json")
                    with dst.open("xb") as o,(RUN/(name+".count.err")).open("xb") as e:
                        subprocess.run([RUN/"q1-diagnostic","--count",source,saved],stdin=subprocess.DEVNULL,
                            stdout=o,stderr=e,timeout=min(4,remain),check=True)
                    got=read_json(dst)
                    req(got["status"]=="count_exact" and got["exact_count"] is True and got["emitted"] is None,
                        "count not exact or output mode incorrect")
                    req((got["old_C"],got["old_Q"],got["old_C_plus_Q"],got["same_shortest_steps"])==
                        (row["old_C"],row["old_Q"],row["old_cost"],row["X"]),"old baseline differs")
                    ref,lower=independent(row)
                    req(got["q1_min_C"]==ref and got["q1_min_C_plus_Q"]==ref+1,"independent exact count differs")
                    delta=ref+1-row["old_cost"]
                    req(got["strictly_better"]==(delta<0),"strict exact compare")
                    row.update(status=("lower" if delta<0 else "tied" if delta==0 else "higher"),
                               q1_C=ref,q1_C_plus_Q=ref+1,delta=delta,quick_lower_plus_Q=lower+1,
                               in_word_lcp_char_checks=got["in_word_lcp_char_checks"],
                               suffix_rounds=got["sa_rounds"],matching_independent=True)
                except (OSError,ValueError,KeyError,subprocess.SubprocessError) as err:
                    row.update(status="unknown",reason=str(err))
        except (OSError,ValueError,subprocess.SubprocessError) as err:
            stop_reason=str(err)
        for row in out:
            if row["status"]=="not_run":row.update(status="unknown",reason=stop_reason or "not reached")
        evidence={"denominator":24,"official_submission_or_score":False,"natural_new_cases":0}
        def sample_summary(sample):
            ds=[row["delta"] for row in sample if "delta" in row]
            lo=sum(d<0 for d in ds)
            return dict(cases=len(sample),exact=len(ds),lower=lo,tied=sum(d==0 for d in ds),
                higher=sum(d>0 for d in ds),unknown=len(sample)-len(ds),sum_delta_known=sum(ds),
                max_gain_removed_delta_known=sum(ds)-min(ds) if lo else sum(ds),
                quick_lower_would_allow_strict=sum(row.get("quick_lower_plus_Q",row["old_cost"])<row["old_cost"] for row in sample))
        num=sample_summary(out)
        evidence["whole"]=num
        evidence["status"]="no_adoption_research_only"
        evidence["stop_this_endpoint_if_empty"]=num["exact"]==24 and num["lower"]==0
        evidence["missing_build_or_budget_reason"]=stop_reason
        evidence["fixed_X_strata"]={f"{a}:{b}":sample_summary([r for r in out if a<=r["X"]<=b])
                                    for a,b in ((0,256),(257,1024),(1025,10**9))}
        write_json(RUN/"CASES.json",out)
        cols=list(dict.fromkeys(k for row in out for k in row))
        with (RUN/"CASES.csv").open("x",newline="") as f:
            w=csv.DictWriter(f,fieldnames=cols,lineterminator="\n");w.writeheader();w.writerows(out)
        write_json(RUN/"SUMMARY.json",evidence)
        print(json.dumps(evidence,sort_keys=True),flush=True)


if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--preflight",action="store_true")
    p.add_argument("--approved-count-only",action="store_true")
    p.add_argument("--receipt-sha")
    a=p.parse_args()
    if a.preflight and not a.approved_count_only:
        write_json(HERE/"PREDECLARED_ASSETS.json",make_receipt())
        print(digest(HERE/"PREDECLARED_ASSETS.json"))
    elif a.approved_count_only and not a.preflight and a.receipt_sha:
        evaluate(a.receipt_sha)
    else:
        raise SystemExit("use --preflight or separately approved --approved-count-only with SHA")
