#!/usr/bin/env python3
"""AHC056 structural-only runner on the single, already sealed, natural input set."""
import argparse
import csv
import fcntl
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import resource
import signal
import subprocess
import sys
import time

N=24
SEAL="a60667d1078d6bfbe5ba4598076815f98601955207aa8fd03cf94bb3bea47cc6"
INPUT_STAGE="d742cde55d53af4b872401cf7deb4f5982f7763587aface3594739f1d60d0728"
INPUT_MANIFEST="5ff83563bb6a0d3e51a71213e4351fefb62ac7e1e52f1ac5a4239aebee706566"
INPUT_BYTES="61cd30d296c84fc99e57d937d82a4e1b2bedf12e6e7753b01986f51cd8af6fe2"
SEEDS="226816ebced5ef259dedb0dc78d618e0b2a0b35e628be3f1a987d7504891682b"
METADATA="aac1e61df5103aed3252d2548880475d1afbc784dba16fc90e13e6f0270f9107"
OLD="f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d"
PLAN="2aba83d1c15ce923fdc487de648685baccbd894d7cfd1a4583f059932ed605df"
DIAGNOSTIC_STAGE="b27c1ba93857a40ab0ac110ac8b405d2d8ebc0ff010bf71ffdae59cf98ba9d41"
RECEIPT="d310a0f808bb290b2ab6c859077eab25ce6782e9c762415c979cad8e537bdb3b"
SOURCES={
    "coverage.cpp":"de00eccc22cc51c2d7e5686c470de1d0c35f6d369c7750324813933b9a64e273",
    "geometry.hpp":"f298839e3e198a7d0e1a547f6bf5ecfd32c42594192f9781c1f1d0088d151eb3",
    "reference.py":"3299a468c575f1cba85a2d6961ea2489fb20394247a3436cee502f3fa72551dc",
    "incumbent.cpp":OLD,
}
SHARED=Path("/workspace/shared")
LOCK=SHARED/"ahc-matched-benchmark.lock"
LEASE=SHARED/("ahc056-structural-capture-"+SEAL+".once")
TOTAL_WALL=150
TOTAL_CPU=60
OLD_SAFETY=4.0
MIN_F=6
MIN_L=3
MIN_COMPLETE=20
KINDS=frozenset(("build_incumbent","build_structure","capture_incumbent","structure","verify"))
FIELDS="""N K T X C Q replay_status total_pairs visited_pairs pair_screen_complete e0_pairs
 edit_lb_min rejected_L48 rejected_support full_1win_true full_2win_true exact_geometry_no
 geometry_unknown two_required tested_window_pairs G_case F_case L_case bridge_add bridge_drop
 geometry_capped dag_capped work_pair_colour work_geo_start work_occurrence_touches
 work_witness_reads work_dag_edges work_grid_bfs_edges""".split()
PROOF_FIELDS=["certificates","negative_reverified","negative_reference_unknown","screen_reference"]
REPORT_FIELDS=["cohort_index","seed","input_sha256","parent_sha256","structure_sha256","verification_sha256",
               "case_status","reason","verifier_status",*FIELDS,*PROOF_FIELDS]


def require(ok,message):
    if not ok:raise ValueError(message)


def digest(path):
    h=sha256()
    with Path(path).open("rb") as fp:
        while block:=fp.read(1<<20):h.update(block)
    return h.hexdigest()


def read_json(path):
    return json.loads(Path(path).read_text())


def check_manifest(root,expected,count):
    sentry=root/"SHA256SUMS"
    require(digest(sentry)==expected,"unexpected manifest hash: "+str(sentry))
    checked={}
    for line in sentry.read_text().splitlines():
        d,name=line.split(maxsplit=1)
        name=Path(name)
        require(name.is_relative_to(".") and ".." not in name.parts and name not in checked,"unsafe manifest path")
        p=root/name
        require(p.is_file() and not p.is_symlink() and digest(p)==d,"artifact hash differs: "+str(name))
        checked[name]=d
    require(len(checked)==count,"manifest entries")
    return checked


def load_csv(path):
    with Path(path).open(newline="") as fp:
        return list(csv.DictReader(fp))


def immutable_inputs(a):
    frozen=Path(a.inputs).resolve(strict=True)
    old=Path(a.incumbent).resolve(strict=True)
    baseline_support=Path(a.diagnostic).resolve(strict=True)
    proposal=Path(a.proposal).resolve(strict=True)
    raw=Path(a.raw_seal).resolve(strict=True)
    require(digest(raw)==SEAL,"incorrect raw SEAL SHA")
    require(check_manifest(frozen,INPUT_STAGE,33)[Path("INPUT_MANIFEST.csv")]==INPUT_MANIFEST,"input CSV SHA")
    require(check_manifest(baseline_support,DIAGNOSTIC_STAGE,33)[Path("runner.py")]==RECEIPT,"prior runner receipt")
    check_manifest(proposal,PLAN,5)
    plan=read_json(proposal/"PLAN.json")
    inv=plan["invariants"]
    gate=plan["advance_only_if"]
    require(plan["sample"]["natural"]==N and plan["incumbent_source_sha256"]==OLD
            and inv["windows_primary"]==inv["windows_max"]==2 and inv["max_window_width"]==24
            and inv["min_frozen_gap"]==1 and inv["exact_old_shortest_moves"]
            and gate["min_complete_pair_screen_cases"]==MIN_COMPLETE
            and gate["min_F_cases"]==MIN_F and gate["min_L_cases"]==MIN_L,
            "proposal/implementation mismatch")
    old_proof=read_json(raw)
    frozen_proof=read_json(frozen/"FREEZE_READBACK.json")
    require(old_proof["baseline_sha"]==digest(old)==OLD and old_proof["natural_n"]==N
            and old_proof["protocol_manifest"]==PLAN and old_proof["research_files"]["runner.py"]==RECEIPT
            and frozen_proof["seal_sha256"]==SEAL and frozen_proof["predeclared_sha256"]==PLAN
            and frozen_proof["official_gen_invocations"]==1 and frozen_proof["old_or_scorer_invocations"]==0,
            "wrong baseline or seal proof")
    for k in ("coverage.cpp","geometry.hpp","reference.py"):
        require(SOURCES[k]==digest(baseline_support/k)==old_proof["research_files"][k],"diagnostic source drift")
    require(digest(frozen/"seeds.txt")==old_proof["seeds_sha"]==SEEDS
            and digest(frozen/"generated.csv")==METADATA and digest(frozen/"INPUT_MANIFEST.csv")==INPUT_MANIFEST,
            "sealed vectors differ")
    seeds=[int(x) for x in (frozen/"seeds.txt").read_text().split()]
    arows=load_csv(frozen/"INPUT_MANIFEST.csv")
    brows=load_csv(frozen/"generated.csv")
    require(len(seeds)==len(set(seeds))==len(arows)==len(brows)==len(old_proof["case_rows"])==N,"denominator")
    rolling=sha256()
    seen=set()
    cases=[]
    for ix,(x,y,s,z) in enumerate(zip(arows,brows,seeds,old_proof["case_rows"])):
        name=f"{ix:04d}"
        v={key:int(x[key]) for key in ("N","K","T","X")}
        require(x["file"]==y["file"]==name and int(x["index"])==z["index"]==ix
                and int(x["seed"])==int(y["seed"])==z["seed"]==s and int(x["stream_counter"])==z["counter"]
                and all(int(y[key])==v[key] for key in v) and v["X"]<=v["T"]<=2*v["X"],"CSV/SEAL metadata")
        payload=frozen/"inputs"/(name+".txt")
        require(not payload.is_symlink(),"symlink input")
        data=payload.read_bytes()
        h=sha256(data).hexdigest()
        require(h==x["input_sha256"] and h not in seen,"new/duplicate input SHA")
        seen.add(h); rolling.update(data)
        require(list(map(int,data.splitlines()[0].split()))==[v["N"],v["K"],v["T"]],"metadata header differs")
        cases.append(dict(index=ix,name=name,seed=s,sha=h,frozen_input=str(payload),**v))
    require(rolling.hexdigest()==INPUT_BYTES,"bad concatenated bytes hash")
    require(set((frozen/"inputs").glob("*.txt"))=={Path(x["frozen_input"]) for x in cases},"unfrozen extra input")
    return cases,old,baseline_support


def claim_once(path,label):
    raw=os.open(path,os.O_CREAT|os.O_EXCL|os.O_WRONLY|os.O_CLOEXEC,0o644)
    with os.fdopen(raw,"w") as fp:
        fp.write(label+"\n")
        fp.flush()
        os.fsync(fp.fileno())


def initial(cases):
    require(len(cases)==N and [r["index"] for r in cases]==list(range(N)),"wrong full denominator")
    return [dict(cohort_index=r["index"],seed=r["seed"],input_sha256=r["sha"],case_status="not_run") for r in cases]


def gates(rows):
    require(len(rows)==N and sorted(r["cohort_index"] for r in rows)==list(range(N)),"denominator is not 24")
    ok=[r for r in rows if r.get("case_status")=="verified_shortest"]
    for row in ok:
        require(row.get("replay_status")=="shortest" and row.get("verifier_status")=="all_positives_match",
                "uncorroborated verified row")
        for key in ("G_case","F_case","L_case","pair_screen_complete"):
            require(type(row.get(key)) in (bool,int) and row[key] in (0,1),"bad binary field")
        require(row["L_case"]<=row["F_case"]<=row["G_case"],"inconsistent positive events")
    counts={k:sum(bool(r[k]) for r in ok) for k in ("G_case","F_case","L_case","pair_screen_complete")}
    counts["verified_shortest"]=len(ok)
    counts["denominator"]=N
    counts["status_counts"]={s:sum(row["case_status"]==s for row in rows)
                             for s in sorted({row["case_status"] for row in rows})}
    counts["advance_to_fixed_only"]=len(ok)==N and counts["F_case"]>=MIN_F and counts["L_case"]>=MIN_L and counts["pair_screen_complete"]>=MIN_COMPLETE
    return counts


def atomic_json(path,data):
    tmp=path.with_name(path.name+".next")
    with tmp.open("x") as f:
        json.dump(data,f,indent=2,sort_keys=True)
        f.write("\n"); f.flush();os.fsync(f.fileno())
    tmp.replace(path)


def write_progress(root,rows):
    atomic_json(root/"CASE_ROWS.json",rows)
    tmp=root/"CASES.csv.next"
    with tmp.open("x",newline="") as f:
        w=csv.DictWriter(f,fieldnames=REPORT_FIELDS,lineterminator="\n")
        w.writeheader();w.writerows(rows)
        f.flush();os.fsync(f.fileno())
    tmp.replace(root/"CASES.csv")


def safe_copy(src,dst,expected):
    data=Path(src).read_bytes()
    require(sha256(data).hexdigest()==expected,"source changed before copy")
    with dst.open("xb") as out:out.write(data)


def cpu_used():
    a=resource.getrusage(resource.RUSAGE_SELF)
    b=resource.getrusage(resource.RUSAGE_CHILDREN)
    return a.ru_utime+a.ru_stime+b.ru_utime+b.ru_stime


class CaptureJobs:
    """Fixed command constructors. No extra-path or arbitrary command interface."""
    def __init__(self,root,verbatim_cases):
        self.root=root
        self.cases=verbatim_cases
        self.cpu_start=cpu_used()
        self.wall_start=time.monotonic()

    def spec(self,kind,index):
        require(kind in KINDS,"not an allowed capture job")
        r=self.root
        if kind=="build_incumbent":
            require(index is None,"compiler index")
            return [Path("/usr/bin/g++"),"-std=gnu++23",r/"sources/incumbent.cpp","-o",r/"incumbent"],None,r/"OLD_BUILD.stdout",r/"OLD_BUILD.stderr",None
        if kind=="build_structure":
            require(index is None,"compiler index")
            return [Path("/usr/bin/g++"),"-std=gnu++23",r/"sources/coverage.cpp","-o",r/"coverage"],None,r/"STRUCTURE_BUILD.stdout",r/"STRUCTURE_BUILD.stderr",None
        require(type(index) is int and 0<=index<N,"invalid sealed ordinal")
        case=self.cases[index]
        source=r/"inputs"/(case["name"]+".txt")
        require(digest(source)==case["sha"],"frozen input changed before child")
        leaf=r/"captures"/case["name"]
        old,structure,proof=(leaf/f for f in ("incumbent.out","structure.json","verification.json"))
        if kind=="capture_incumbent":
            require((leaf/"PARENT_ONCE").exists() and not old.exists(),"parent launched already or without lease")
            return [r/"incumbent"],source,old,leaf/"incumbent.err",OLD_SAFETY
        if kind=="structure":
            require(old.exists(),"missing preserved parent")
            return [r/"coverage","--natural-case",source,old],None,structure,leaf/"structure.err",None
        require(kind=="verify" and structure.exists(),"missing preserved structure")
        return [sys.executable,"-B",r/"sources/reference.py",source,old,structure],None,proof,leaf/"verification.err",None

    def run(self,kind,index=None):
        remain=min(TOTAL_WALL-(time.monotonic()-self.wall_start),TOTAL_CPU-(cpu_used()-self.cpu_start))
        argv,stdin,out,err,limit=self.spec(kind,index)
        if limit is not None:remain=min(limit,remain)
        if remain<=0:raise TimeoutError("capture safety budget exhausted")
        launched=False;code=None
        try:
            with out.open("xb") as so,err.open("xb") as se:
                fd=stdin.open("rb") if stdin is not None else None
                try:
                    with subprocess.Popen([str(x) for x in argv],stdin=fd if fd is not None else subprocess.DEVNULL,
                                          stdout=so,stderr=se,start_new_session=True) as proc:
                        launched=True
                        try:code=proc.wait(timeout=remain)
                        except subprocess.TimeoutExpired:
                            try:os.killpg(proc.pid,signal.SIGKILL)
                            except ProcessLookupError:pass
                            code=proc.wait()
                            raise TimeoutError("capture job safety budget exhausted") from None
                finally:
                    if fd is not None:fd.close()
        finally:
            with (self.root/"JOBS.jsonl").open("a") as fp:
                fp.write(json.dumps({"kind":kind,"index":index,"launched":launched,"return_code":code,
                                     "argv":[str(x) for x in argv]},sort_keys=True)+"\n")
        require(code==0,"capture job failed: "+kind)


def payload_map(root):
    return {str(p.relative_to(root)):digest(p) for p in sorted(root.rglob("*"))
            if p.is_file() and p.name!="RESULTS_SHA256.json"}


def capture(a):
    require(a.approved_capture_and_structure_only,"separate approval for natural capture required")
    require(a.cpu==8,"only predeclared CPU8 is permitted")
    cases,old,diag=immutable_inputs(a)
    root=Path(a.work).resolve()
    with LOCK.open("rb") as lock:
        fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
        require(8 in os.sched_getaffinity(0),"CPU8 unavailable")
        require(not root.exists(),"capture output root already exists")
        # Global immutable-seal lease is consumed before any compiler/solver can start.
        # Even choosing a different output directory cannot bypass this marker.
        claim_once(LEASE,f"seal={SEAL} {root}; natural capture attempted; never clear or rerun")
        os.sched_setaffinity(0,{8})
        root.mkdir(parents=False,exist_ok=False)
        rows=initial(cases)
        write_progress(root,rows)
        s=CaptureJobs(root,cases)
        stop_reason=None
        try:
            atomic_json(root/"CAPTURE_RECEIPT.json",{"seal":SEAL,"input_manifest":INPUT_MANIFEST,"input_stage":INPUT_STAGE,
                "plan":PLAN,"source_old":OLD,"new_entry_sha":digest(__file__),"affinity":sorted(os.sched_getaffinity(0)),
                "generation_in_this_entry":False,"scoring_in_this_entry":False})
            (root/"sources").mkdir()
            (root/"inputs").mkdir()
            for filename,h in SOURCES.items():
                safe_copy(old if filename=="incumbent.cpp" else diag/filename,root/"sources"/filename,h)
            for case in cases:
                safe_copy(case["frozen_input"],root/"inputs"/(case["name"]+".txt"),case["sha"])
            for kind in ("build_incumbent","build_structure"):s.run(kind)
            atomic_json(root/"BINARIES.json",{"incumbent":digest(root/"incumbent"),"coverage":digest(root/"coverage")})
            # Phase one: collect and seal all old stdout before a single structural inspection.
            for ix,row in enumerate(rows):
                leaf=root/"captures"/cases[ix]["name"]
                leaf.mkdir(parents=True,exist_ok=False)
                claim_once(leaf/"PARENT_ONCE",f"single old stdout attempt, sealed case index {ix}")
                row["case_status"]="parent_attempted"
                write_progress(root,rows)
                try:
                    s.run("capture_incumbent",ix)
                    row["case_status"]="parent_captured"
                except (OSError,TimeoutError,ValueError) as err:
                    row["case_status"]="capture_incumbent_failed"
                    row["reason"]=str(err)
                finally:
                    parent_file=leaf/"incumbent.out"
                    if parent_file.exists():row["parent_sha256"]=digest(parent_file)
                    write_progress(root,rows)
            atomic_json(root/"PARENT_CAPTURE_BOUNDARY.json",{
                "seal":SEAL,"count":N,
                "baseline_phase":[{k:row[k] for k in ("cohort_index","seed","input_sha256","case_status","parent_sha256") if k in row}
                                  for row in rows]})
            # Phase two has no call to capture_incumbent. No alternate parents can be chosen.
            for ix,row in enumerate(rows):
                if row["case_status"]!="parent_captured":continue
                leaf=root/"captures"/cases[ix]["name"]
                require(digest(leaf/"incumbent.out")==row["parent_sha256"],"parent stdout changed after boundary freeze")
                for kind,result_file,hash_key in (("structure","structure.json","structure_sha256"),
                                                   ("verify","verification.json","verification_sha256")):
                    try:
                        s.run(kind,ix)
                        row[hash_key]=digest(leaf/result_file)
                        if kind=="structure":
                            struct=read_json(leaf/result_file)
                            row.update({k:struct[k] for k in FIELDS if k in struct})
                        if kind=="verify":
                            proof=read_json(leaf/result_file)
                            row["verifier_status"]=proof["status"]
                            row.update({k:proof[k] for k in PROOF_FIELDS if k in proof})
                            row["case_status"]="verified_shortest" if row["replay_status"]=="shortest" and proof["status"]=="all_positives_match" else row["replay_status"]
                    except (OSError,TimeoutError,ValueError,KeyError) as err:
                        row["case_status"]=kind+"_failed"
                        row["reason"]=str(err)
                        if (leaf/result_file).exists():row[hash_key]=digest(leaf/result_file)
                        break
                    finally:
                        write_progress(root,rows)
        except (OSError,TimeoutError,ValueError,KeyError) as e:
            stop_reason=str(e)
        finally:
            if stop_reason:
                for row in rows:
                    if row["case_status"]=="not_run":row["reason"]=stop_reason
            write_progress(root,rows)
            answer=gates(rows)
            answer["stop_reason"]=stop_reason
            atomic_json(root/"SUMMARY.json",answer)
            atomic_json(root/"RESULTS_SHA256.json",payload_map(root))
            print(json.dumps(answer,sort_keys=True))


def output_readback(root,case_index,synthetic_dispatch_metadata=False):
    expected=read_json(root/"RESULTS_SHA256.json")
    require(expected==payload_map(root),"run payload hashes changed")
    rows=read_json(root/"CASE_ROWS.json")
    csv_rows=load_csv(root/"CASES.csv")
    require(len(rows)==len(csv_rows)==N and [r["cohort_index"] for r in rows]==list(range(N)),"rows lost or reordered")
    require(len(case_index)==N,"no sealed case vector")
    if not synthetic_dispatch_metadata:
        jobs_file=root/"JOBS.jsonl"
        jobs=[json.loads(line) for line in jobs_file.read_text().splitlines()] if jobs_file.exists() else []
        require(all(job["kind"] in KINDS for job in jobs),"out-of-scope job in raw manifest")
        captured=[job["index"] for job in jobs if job["kind"]=="capture_incumbent" and job["launched"]]
        require(len(set(captured))==len(captured),"duplicate captured parent in raw manifest")
        primary=[i for i,j in enumerate(jobs) if j["kind"]=="capture_incumbent"]
        downstream=[i for i,j in enumerate(jobs) if j["kind"] in ("structure","verify")]
        boundary_file=root/"PARENT_CAPTURE_BOUNDARY.json"
        if downstream:
            require(primary and max(primary)<min(downstream) and boundary_file.is_file(),"natural analysis started before frozen parents")
        if boundary_file.exists():
            b=read_json(boundary_file)
            require(b["seal"]==SEAL and b["count"]==len(b["baseline_phase"])==N,"parent boundary wrong seal")
            for row,old in zip(rows,b["baseline_phase"]):
                require(all(row.get(k)==old.get(k) for k in ("cohort_index","seed","input_sha256","parent_sha256")),
                        "parent boundary no longer matches final raw row")
    for row,r_csv,case in zip(rows,csv_rows,case_index):
        require(row["cohort_index"]==case["index"] and row["seed"]==case["seed"] and
                row["input_sha256"]==case["sha"],"row does not bind to seal")
        require(set(r_csv)==set(REPORT_FIELDS) and all(r_csv[k]==str(row.get(k,"")) for k in REPORT_FIELDS),"CSV and JSON differ")
        if synthetic_dispatch_metadata:
            require(row["case_status"]!="verified_shortest","all-fail QA may not manufacture verification")
            continue
        leaf=root/"captures"/case["name"]
        # Every retained raw artifact whose hash is claimed must exist; no solver rerun.
        for filename,key in (("incumbent.out","parent_sha256"),("structure.json","structure_sha256"),("verification.json","verification_sha256")):
            if key in row:require(digest(leaf/filename)==row[key],"raw case mismatch")
        if row["case_status"]=="verified_shortest":
            s=read_json(leaf/"structure.json")
            q=read_json(leaf/"verification.json")
            require(all(row[k]==s[k] for k in FIELDS if k in s) and
                    row["verifier_status"]==q["status"]=="all_positives_match"
                    and all(row[k]==q[k] for k in PROOF_FIELDS if k in q),"raw evidence/status mismatch")
    value=read_json(root/"SUMMARY.json")
    require({k:v for k,v in value.items() if k!="stop_reason"}==gates(rows),"summary does not match raw rows")
    return value


def main():
    p=argparse.ArgumentParser(description=__doc__)
    subs=p.add_subparsers(dest="action",required=True)
    for name in ("readback-inputs","capture","readback-result"):
        s=subs.add_parser(name)
        for a in ("inputs","raw-seal","incumbent","diagnostic","proposal"):s.add_argument("--"+a,required=True)
        if name!="readback-inputs":s.add_argument("--work",required=True)
        if name=="capture":
            s.add_argument("--cpu",type=int,required=True)
            s.add_argument("--approved-capture-and-structure-only",action="store_true")
    a=p.parse_args()
    if a.action=="capture":capture(a)
    else:
        cases,_,_=immutable_inputs(a)
        if a.action=="readback-result":
            result=output_readback(Path(a.work).resolve(strict=True),cases)
        else:
            result={"raw_seal_sha256":SEAL,"input_manifest_sha256":INPUT_MANIFEST,
                    "input_aggregate_sha256":INPUT_BYTES,"baseline_sha256":OLD,"all_24_sealed_inputs_rechecked":True,
                    "natural_solver_invocations":0,"scorer_invocations":0}
        print(json.dumps(result,sort_keys=True))


if __name__=="__main__":
    main()
