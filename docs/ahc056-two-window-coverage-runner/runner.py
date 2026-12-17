#!/usr/bin/env python3
"""AHC056 new-input runbook. Natural modes require explicit later approval and are not default."""
import argparse
import csv
import fcntl
import hashlib
import json
import os
from pathlib import Path
import re
import resource
import signal
import subprocess
import sys
import time

HERE=Path(__file__).resolve().parent
INCUMBENT_SHA="f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d"
OFFICIAL_LIST_SHA="c7a6f9526da67d83d1f8fed006e1b8f5edc8e4134444cf954e400a4dcd8bd130"
OFFICIAL_ZIP_SHA="51954f94791b30020d983a87ec442bdf6aeff8a393814fed4f3745c8ea655ad7"
PROTOCOL_SHA="2aba83d1c15ce923fdc487de648685baccbd894d7cfd1a4583f059932ed605df"
SEED_DOMAIN="ahc056/two-window-cover/gate-v1/"
NATURAL_N=24
REQUIRED_ROLES={
    "official","preceding-v2","held","extra","previous-dag","dev-prior",
    "joint","capacity","live","one-gap","slack","stationary","context"
}
FILES_FOR_SEAL=("coverage.cpp","geometry.hpp","reference.py","runner.py")
STRUCT_FIELDS=(
    "N K T X C Q replay_status total_pairs visited_pairs pair_screen_complete e0_pairs "
    "edit_lb_min rejected_L48 rejected_support full_1win_true full_2win_true exact_geometry_no "
    "geometry_unknown two_required tested_window_pairs G_case F_case L_case bridge_add bridge_drop "
    "geometry_capped dag_capped work_pair_colour work_geo_start work_occurrence_touches "
    "work_witness_reads work_dag_edges work_grid_bfs_edges"
).split()
CASE_FIELDS=[
    "cohort_index","seed","input_sha","parent_sha","case_status","reason","verifier_status",
    "certificates","negative_reverified","negative_reference_unknown","screen_reference",
    *STRUCT_FIELDS,
]


def require(test,msg):
    if not test: raise ValueError(msg)


def sha(p):
    h=hashlib.sha256()
    with Path(p).open("rb") as f:
        while b:=f.read(1<<20):h.update(b)
    return h.hexdigest()


def read_seed_file(path,field):
    if field=="tokens":
        items=Path(path).read_text().split()
    else:
        with Path(path).open(newline="") as file:
            rows=csv.DictReader(file)
            require(field in (rows.fieldnames or []),"seed column missing")
            items=[r[field] for r in rows]
    require(items and all(re.fullmatch(r"[0-9]+",x or "") for x in items),"invalid/empty seed file")
    seeds=[int(x) for x in items]
    require(all(0<=s<1<<64 for s in seeds),"seed is not u64")
    return seeds


def read_ledger(catalog,workspace,official_sha=OFFICIAL_LIST_SHA):
    spec=json.loads(Path(catalog).read_text())
    require(spec["schema"]=="ahc056-exclusion-v1","ledger schema")
    root=Path(workspace).resolve()
    results=[]; paths=set(); role=set(); used=set(); official=0
    for item in spec["sources"]:
        p=(root/item["path"]).resolve()
        require(p.is_relative_to(root) and p not in paths,"outside/duplicate ledger entry")
        paths.add(p)
        column=item["seed_column"]
        require(column in ("tokens","seed"),"unknown seed decoding")
        digest=sha(p)
        seeds=read_seed_file(p,column)
        if item["role"]=="official":
            require(official==0 and digest==official_sha and len(seeds)==len(set(seeds))==2000,
                    "wrong official IDs or hash")
            official=2000
        role.add(item["role"]); used.update(seeds)
        results.append({"role":item["role"],"source":item["path"],"seed_column":column,
                        "rows":len(seeds),"unique":len(set(seeds)),"sha256":digest})
    require(REQUIRED_ROLES<=role and official==2000,"missing mandatory ledger source")
    preview={"schema":spec["schema"],"catalog_sha256":sha(catalog),"unique_exclusions":len(used),
             "official_count":official,"sources":results}
    return preview,used


def dump(path,obj,exclusive=False):
    with Path(path).open("x" if exclusive else "w") as fp:
        json.dump(obj,fp,ensure_ascii=False,indent=2,sort_keys=True)
        fp.write("\n")


def verify_proposal(path):
    root=Path(path).resolve()
    manifest=root/"SHA256SUMS"
    require(sha(manifest)==PROTOCOL_SHA,"wrong original predeclared manifest")
    expected={"README.md","EXACT_COVER.md","PROTOCOL.md","CONTROLS.md","PLAN.json"}
    read=set()
    for raw in manifest.read_text().splitlines():
        args=raw.split()
        require(len(args)==2 and args[1] in expected and args[1] not in read,"invalid predeclared manifest")
        h,name=args
        require(sha(root/name)==h,"predeclared artifact changed")
        read.add(name)
    require(read==expected,"incomplete predeclared plan")
    plan=json.loads((root/"PLAN.json").read_text())
    require(plan["seed_domain"]==SEED_DOMAIN and plan["sample"]["natural"]==NATURAL_N and
            plan["incumbent_source_sha256"]==INCUMBENT_SHA and
            plan["invariants"]["windows_primary"]==plan["invariants"]["windows_max"]==2 and
            plan["invariants"]["max_window_width"]==24 and plan["invariants"]["min_frozen_gap"]==1 and
            plan["advance_only_if"]["min_F_cases"]==6 and plan["advance_only_if"]["min_L_cases"]==3 and
            plan["advance_only_if"]["min_complete_pair_screen_cases"]==20,"execution/proposal mismatch")
    return root


def issue_after_explicit_approval(used,approval):
    require(approval,"natural ID issue needs separate explicit approval")
    # Not called on readback, selftests, import, or any synthetic path.
    seen=set(used)
    found=[]
    for i in range(1_000_000):
        token=hashlib.sha256((SEED_DOMAIN+str(i)).encode()).digest()
        r=int.from_bytes(token[:8],"big")
        if r in seen:continue
        seen.add(r);found.append({"index":len(found),"counter":i,"seed":r})
        if len(found)==NATURAL_N:return found
    raise RuntimeError("seed stream cap")


def freeze(a):
    require(a.explicit_parent_go,"no approval flag: seed plan not issued")
    plan_root=verify_proposal(a.proposal_dir)
    preview,used=read_ledger(a.catalog,a.workspace)
    require(preview==json.loads(Path(a.reviewed_ledger).read_text()),"ledger changed or not reviewed")
    require(sha(a.baseline)==INCUMBENT_SHA,"wrong frozen incumbent")
    require(sha(a.official_zip)==OFFICIAL_ZIP_SHA,"wrong official archive")
    require(re.fullmatch("[0-9a-f]{64}",a.gen_sha) and sha(a.gen)==a.gen_sha,"wrong frozen gen binary")
    here={name:sha(HERE/name) for name in FILES_FOR_SEAL}
    cases=issue_after_explicit_approval(used,True)
    root=Path(a.run_dir).resolve()
    root.mkdir(parents=False,exist_ok=False)
    seeds=root/"seeds.txt"
    seeds.write_text(''.join(str(x["seed"])+"\n" for x in cases))
    seal={"protocol_manifest":PROTOCOL_SHA,"proposal_dir":str(plan_root),"natural_n":NATURAL_N,"case_rows":cases,
          "catalog":str(Path(a.catalog).resolve()),"workspace":str(Path(a.workspace).resolve()),
          "preview":preview,"baseline":str(Path(a.baseline).resolve()),"baseline_sha":INCUMBENT_SHA,
          "official_zip":str(Path(a.official_zip).resolve()),"zip_sha":OFFICIAL_ZIP_SHA,
          "gen":str(Path(a.gen).resolve()),"gen_sha":a.gen_sha,"research_files":here,
          "seeds_sha":sha(seeds)}
    dump(root/"SEAL.json",seal,True)
    print(json.dumps({"sealed":True,"cases":len(cases),"seal_sha":sha(root/"SEAL.json")},sort_keys=True))


def declare_once(path):
    with Path(path).open("x") as fp:
        fp.write("The sole approved natural attempt was opened. Do not retry or replace cases.\n")


def raw_rows(cases):
    require(len(cases)==NATURAL_N and [x["index"] for x in cases]==list(range(NATURAL_N)) and
            len({x["seed"] for x in cases})==NATURAL_N,"wrong full denominator seed plan")
    return [{"cohort_index":x["index"],"seed":x["seed"],"case_status":"not_run"} for x in cases]


def summary(rows):
    require(len(rows)==NATURAL_N and sorted(x["cohort_index"] for x in rows)==list(range(NATURAL_N)),
            "24-case denominator not complete")
    result={}
    verified=[r for r in rows if r["case_status"]=="ok" and r.get("replay_status")=="shortest"
              and r.get("verifier_status")=="all_positives_match"]
    for key in ("G_case","F_case","L_case","pair_screen_complete"):
        result[key+"_cases"]=sum(bool(r[key]) for r in verified)
    result["both_legal_and_verified"]=len(verified)
    result["denominator"]=NATURAL_N
    result["status_counts"]={s:sum(r["case_status"]==s for r in rows) for s in sorted({r["case_status"] for r in rows})}
    result["advance_to_next_fixed_only"]=(
        len(verified)==NATURAL_N and result["pair_screen_complete_cases"]>=20 and
        result["F_case_cases"]>=6 and result["L_case_cases"]>=3
    )
    return result


def cpu_used():
    r=resource.getrusage(resource.RUSAGE_SELF)
    q=resource.getrusage(resource.RUSAGE_CHILDREN)
    return r.ru_utime+r.ru_stime+q.ru_utime+q.ru_stime


class RunBudget:
    def __init__(self,root):
        self.start=time.monotonic()
        self.cpu_start=cpu_used()
        self.log=root/"command-ledger.jsonl"
    def run(self,argv,output,errors,stdin=None,limit=None):
        commands=[str(x) for x in argv]
        remain=min(150-(time.monotonic()-self.start),60-(cpu_used()-self.cpu_start))
        if limit is not None:remain=min(remain,limit)
        if remain<=0:raise TimeoutError("global run limit")
        with Path(output).open("xb") as o,Path(errors).open("xb") as e:
            fd=Path(stdin).open("rb") if stdin is not None else None
            returned=None
            attempt=False
            try:
                with subprocess.Popen(commands,stdin=fd if fd is not None else subprocess.DEVNULL,
                                      stdout=o,stderr=e,start_new_session=True) as proc:
                    attempt=True
                    try:
                        returned=proc.wait(timeout=remain)
                    except subprocess.TimeoutExpired:
                        try:os.killpg(proc.pid,signal.SIGKILL)
                        except ProcessLookupError:pass
                        returned=proc.wait()
                        raise TimeoutError("job budget deadline") from None
            finally:
                if fd is not None:fd.close()
                with self.log.open("a") as fp:
                    fp.write(json.dumps({"command":commands,"launched":attempt,"returncode":returned,
                                         "stdout":str(output),"stderr":str(errors)},
                                        ensure_ascii=False,sort_keys=True)+"\n")
        if returned!=0:raise RuntimeError("command failed: "+str(returned))


def files_in(root):
    return {str(p.relative_to(root)):sha(p) for p in sorted(root.rglob("*"))
            if p.is_file() and p.name!="RUN_SHA256SUMS.json"}


def run_natural(a):
    require(a.explicit_parent_go,"no approval flag: solver/gen not run")
    root=Path(a.run_dir).resolve()
    require(sha(root/"SEAL.json")==a.seal_sha,"seal not verified before run")
    seal=json.loads((root/"SEAL.json").read_text())
    require(seal["protocol_manifest"]==PROTOCOL_SHA and seal["natural_n"]==NATURAL_N,"wrong proposal")
    verify_proposal(seal["proposal_dir"])
    require(sha(root/"seeds.txt")==seal["seeds_sha"],"seed file changed")
    baseline=Path(seal["baseline"]); gen=Path(seal["gen"])
    require(sha(baseline)==seal["baseline_sha"]==INCUMBENT_SHA,"wrong old solver")
    require(sha(seal["official_zip"])==seal["zip_sha"]==OFFICIAL_ZIP_SHA,"wrong official archive")
    require(sha(gen)==seal["gen_sha"],"gen changed")
    for name in FILES_FOR_SEAL:require(sha(HERE/name)==seal["research_files"][name],"research file changed")
    preview,excluded=read_ledger(seal["catalog"],seal["workspace"])
    require(preview==seal["preview"],"old seed ledger changed; lack of fresh approval")
    cases=seal["case_rows"]
    # No new issue; cross-check the frozen text against the case manifest and dedupe.
    by_line=read_seed_file(root/"seeds.txt","tokens")
    require(by_line==[r["seed"] for r in cases] and not set(by_line)&excluded,"seed set mismatch")
    rows=raw_rows(cases)
    lock=Path("/workspace/shared/ahc-matched-benchmark.lock")
    require(lock.is_file(),"unknown shared lock path")
    with lock.open("rb") as guard:
        fcntl.flock(guard,fcntl.LOCK_EX|fcntl.LOCK_NB)
        require(a.cpu in os.sched_getaffinity(0),"requested CPU unavailable")
        os.sched_setaffinity(0,{a.cpu})
        declare_once(root/"ATTEMPT")
        stop_reason=None
        tb=RunBudget(root)
        try:
            dump(root/"RUN_META.json",{"affinity":sorted(os.sched_getaffinity(0)),"seal_sha":a.seal_sha,
                 "script_sha":sha(HERE/"runner.py"),"purpose":"structural only; no candidate/official score"},True)
            out_bin=root/"incumbent"
            geo_bin=root/"coverage"
            tb.run(["g++","-std=gnu++23",baseline,"-o",out_bin],root/"incumbent.build",root/"incumbent.build.err")
            tb.run(["g++","-std=gnu++23",HERE/"coverage.cpp","-o",geo_bin],root/"coverage.build",root/"coverage.build.err")
            dump(root/"BINARIES.json",{"incumbent":sha(out_bin),"coverage":sha(geo_bin)},True)
            tb.run([gen,root/"seeds.txt","-d",root/"inputs","-v"],root/"generated.csv",root/"gen.err")
            with (root/"generated.csv").open(newline="") as f:
                generated=list(csv.DictReader(f))
            require(len(generated)==NATURAL_N and [int(x["seed"]) for x in generated]==by_line,"gen changed seed order/count")
            paths=[];input_shas=set()
            for row,x in zip(rows,generated):
                basename=x["file"];require(re.fullmatch("[0-9]+",basename),"unknown input name")
                src=root/"inputs"/(basename+".txt")
                row["input_sha"]=sha(src)
                require(row["input_sha"] not in input_shas,"duplicate official generation")
                input_shas.add(row["input_sha"]);paths.append(src)
            for row,source in zip(rows,paths):
                work=root/"captures"/f"{row['cohort_index']:02d}"
                work.mkdir(parents=True,exist_ok=False)
                old=work/"incumbent.out"
                declare_once(work/"PARENT_ONCE")
                row["case_status"]="old_attempted"
                try:
                    tb.run([out_bin],old,work/"incumbent.err",source,limit=4.0)
                except (RuntimeError,TimeoutError) as e:
                    row["case_status"]="old_failed";row["reason"]=str(e)
                    if old.exists():row["parent_sha"]=sha(old)
                    continue
                row["parent_sha"]=sha(old)
                geom=work/"structure.json"
                try:
                    tb.run([geo_bin,"--natural-case",source,old],geom,work/"structure.err")
                    result=json.loads(geom.read_text())
                    row.update({key:result[key] for key in STRUCT_FIELDS if key in result})
                except (RuntimeError,TimeoutError,ValueError) as e:
                    row["case_status"]="structure_failed";row["reason"]=str(e);continue
                proof=work/"verification.json"
                try:
                    tb.run([sys.executable,"-B",HERE/"reference.py",source,old,geom],proof,work/"verification.err")
                    checked=json.loads(proof.read_text())
                    row["verifier_status"]=checked["status"]
                    row.update({k:checked[k] for k in ("certificates","negative_reverified",
                                "negative_reference_unknown","screen_reference") if k in checked})
                except (RuntimeError,TimeoutError,ValueError,KeyError) as e:
                    row["case_status"]="independent_failed";row["reason"]=str(e);continue
                row["case_status"]="ok" if row["replay_status"]=="shortest" else row["replay_status"]
        except (OSError,RuntimeError,TimeoutError,ValueError,KeyError) as e:
            stop_reason=str(e)
        finally:
            if stop_reason is not None:
                for r in rows:
                    if r["case_status"]=="not_run":r["reason"]=stop_reason
            with (root/"CASES.csv").open("x",newline="") as f:
                writer=csv.DictWriter(f,fieldnames=CASE_FIELDS)
                writer.writeheader();writer.writerows(rows)
            s=summary(rows)
            s["run_stop_reason"]=stop_reason
            dump(root/"SUMMARY.json",s,True)
            dump(root/"RUN_SHA256SUMS.json",files_in(root),True)
            print(json.dumps(s,sort_keys=True))


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    sub=cli.add_subparsers(dest="action",required=True)
    ledger=sub.add_parser("ledger",help="old exclusion metadata only; no new seed derivation")
    for k in ("catalog","workspace","out"):ledger.add_argument("--"+k,required=True)
    f=sub.add_parser("freeze",help="DO NOT call without explicit permission to issue new natural IDs")
    for k in ("catalog","workspace","reviewed-ledger","proposal-dir","baseline","official-zip","gen","gen-sha","run-dir"):
        f.add_argument("--"+k,required=True)
    f.add_argument("--explicit-parent-go",action="store_true")
    r=sub.add_parser("execute",help="DO NOT call without separate explicit permission to run natural")
    for k in ("run-dir","seal-sha"):r.add_argument("--"+k,required=True)
    r.add_argument("--cpu",required=True,type=int)
    r.add_argument("--explicit-parent-go",action="store_true")
    a=cli.parse_args()
    if a.action=="ledger":
        result,_=read_ledger(a.catalog,a.workspace)
        dump(a.out,result,True)
        print(json.dumps({"old_sources":len(result["sources"]),"old_distinct_ids":result["unique_exclusions"],
                          "output_sha":sha(a.out),"candidate_ids_output":False},sort_keys=True))
    elif a.action=="freeze":freeze(a)
    else:run_natural(a)


if __name__=="__main__":
    main()
