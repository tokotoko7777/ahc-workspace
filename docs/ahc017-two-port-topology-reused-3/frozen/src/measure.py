"""One entry, fixed 6 source blobs, Linux FD lock with CPU8. No solver invocation."""
import argparse
import fcntl
import hashlib
import json
import os
from pathlib import Path
import re
import sys

import artificial
import decide
import dsu
import readback
import walk

SEAL_SHA="0e2a64a00018b3c5236c1b17b19ba8b2098d87ec4d6b4b9de3ccba682f1b3f4e"
LOCK=Path("/workspace/shared/ahc-matched-benchmark.lock")
OUT=Path("ahc017_two_port_topology_exec_20261217/sealed-run-once")
DEV=Path("ahc017_cut_holes_20261216/run/dev")
SELECTED=[("0000",[1,5,10]),("0001",[1,7,13]),("0003",[1,8,16])]
LIMITS={"input":131072,"schedule":65536}

def require(condition, why):
    if not condition:
        raise ValueError(why)

def encoded(obj):
    return (json.dumps(obj,sort_keys=True,ensure_ascii=True,indent=2)+"\n").encode()

def sha(raw):
    return hashlib.sha256(raw).hexdigest()

def store(out,name,obj):
    final=out/name
    temp=out/(name+".incomplete")
    require(not final.exists(),f"output slot already exists: {name}")
    with temp.open("xb") as f:
        f.write(encoded(obj));f.flush();os.fsync(f.fileno())
    os.replace(temp,final)

def verify_entry(root,out,stage,stage_digest):
    require(re.fullmatch("[0-9a-f]{64}",stage_digest) is not None, "stage SHA syntax")
    require(sha((stage/"SHA256SUMS").read_bytes())==stage_digest,"entrant stage mismatch")
    require(root == root.resolve(strict=True) and stage.is_relative_to(root) and out==root/OUT,
            "workspace/stage isolation")
    require(out.is_dir() and out.resolve(strict=True)==out and (out/"lock.log").is_file() and
            not (out/"ATTEMPT.json").exists(), "expected one-shot folder/receipt absent")
    require(os.sched_getaffinity(0)=={8},"CPU8 is not isolated affine task")
    a,b=os.fstat(9),LOCK.stat()
    require((a.st_dev,a.st_ino)==(b.st_dev,b.st_ino),"common lock FD 9 not inherited")
    # Same open-file description as the wrapper. Does not release the lock.
    fcntl.flock(9,fcntl.LOCK_EX|fcntl.LOCK_NB)
    raw=(stage/"protocol/SEAL.json").read_bytes()
    require(sha(raw)==SEAL_SHA,"sealed metadata changed")
    seal=json.loads(raw)
    require(seal["status"]=="SEALED_RECEIPT_ONLY_UNRUN", "prematurely opened metadata")
    require([(r["file"],r["closed_days_1_based"]) for r in seal["selected"]]==SELECTED,"different cases or days")
    require([seal[x] for x in ("closed_day_denominator","cases_denominator","open_control_denominator")]==[9,3,3],
            "denominators changed")
    return seal

def capture(root, seal):
    blobs={}; logs=[]
    for spec in seal["selected"]:
        case=spec["file"]
        paths={"input":DEV/"in"/f"{case}.txt",
               "schedule":DEV/f"{case}.old.mono-alldays-init-dev.out"}
        got={}
        for kind,p in paths.items():
            expectation=spec[f"previous_{kind}_sha256"]
            row=dict(case=case,kind=kind,path=p.as_posix(),previous_sha256=expectation,
                     actual_sha256=None,bytes=None,status="ERROR")
            try:
                require(Path(spec[f"future_{kind}_path"])==p,"file identity changed")
                path=root/p
                require(path.resolve(strict=True)==path and path.is_file(),"payload missing or symlink")
                with path.open("rb") as f:
                    raw=f.read(LIMITS[kind]+1)
                require(len(raw)<=LIMITS[kind],"bounded payload exceeded")
                row.update(actual_sha256=sha(raw),bytes=len(raw))
                require(row["actual_sha256"]==expectation,"payload SHA mismatch")
                row["status"]="OK"
                got[kind]=raw
            except (OSError,ValueError) as e:
                row["reason"]=type(e).__name__+": "+str(e)
            logs.append(row)
        blobs[case]=got
    return blobs,dict(all_payloads_match=len(logs)==6 and all(x["status"]=="OK" for x in logs),
                       metadata_seal_sha256=SEAL_SHA, files=logs)

def run(root,out,stage,stage_sha):
    sealed=verify_entry(root,out,stage,stage_sha)
    store(out,"ATTEMPT.json",dict(status="ONCE",stage_sha256=stage_sha,metadata_sha256=SEAL_SHA,
                                  fixed_denominators=[9,3,3],no_retry=True,cpu=8))
    try:
        qt=artificial.qa()
    except Exception as e:
        qt=dict(ok=False, reason=type(e).__name__+": "+str(e))
    store(out,"SYNTHETIC_QA.json",qt)
    if qt["ok"]:
        blobs, captures = capture(root,sealed)
    else:
        blobs={};captures=dict(all_payloads_match=False,status="NOT_OPENED_QA_FAILED",files=[],
                               metadata_seal_sha256=SEAL_SHA)
    store(out,"PAYLOAD_RECEIPT.json",captures)
    p1=[];p2=[]
    with (out/"ROW_JOURNAL.jsonl").open("xb") as journal:
        for spec in sealed["selected"]:
            case=spec["file"]; problem=None; a=None; b=None
            if not qt["ok"]:
                problem="SYNTHETIC_QA_FAILED_NO_PAYLOAD"
            elif not captures["all_payloads_match"]:
                problem="PAYLOAD_FAILURE_ALL_PARSE_SKIPPED"
            else:
                try:
                    raw,assignment=(blobs[case][k] for k in ("input","schedule"))
                    a=walk.parse_shape(raw,assignment,spec)
                    b=dsu.decode(raw,assignment,spec)
                    require(a[0]==b[0] and a[1]==b[1] and list(a[2])==b[2],"independent parsing disagreement")
                except (OSError,AssertionError,ValueError) as e:
                    problem=type(e).__name__+": "+str(e)
            for day in (*spec["closed_days_1_based"],spec["separate_open_day"]):
                row=dict(case=case,day=day,status="SKIPPED",topology=None)
                wa,db = row.copy(),row.copy()
                if problem is not None:
                    wa["problem"]=db["problem"]=problem
                else:
                    try:
                        u,w=walk.partition(*a,day)
                        v,z=dsu.inspect(*b,day)
                        if u!=v:
                            store(out,f"{case}-day-{day}-mismatch.json",dict(walk=u,dsu=v))
                            raise ValueError("component, chain or row topology disagrees")
                        wa.update(status="OK",topology=u,algorithm_counts=w)
                        db.update(status="OK",topology=v,algorithm_counts=z)
                    except (OSError,AssertionError,ValueError) as e:
                        wa["status"]=db["status"]="ERROR"
                        wa["problem"]=db["problem"]=type(e).__name__+": "+str(e)
                journal.write((json.dumps(dict(walk=wa,dsu=db),sort_keys=True,separators=(",",":"))+"\n").encode())
                journal.flush();os.fsync(journal.fileno())
                p1.append(wa);p2.append(db)
    store(out,"PRIMARY.json",p1)
    store(out,"INDEPENDENT.json",p2)
    verdict=decide.decide(p1,sealed)
    store(out,"DECISION.json",verdict)
    store(out,"READBACK.json",readback.verify(out,sealed))
    print("FIXED_CAP_TOPOLOGY",verdict["status"],verdict["rows_done"],"/12")
    return 3 if verdict["status"]=="INCOMPLETE_FAILURE" else 0

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--workspace",type=Path,required=True)
    p.add_argument("--one-shot-out",type=Path,required=True)
    p.add_argument("--stage-sha256",required=True)
    a=p.parse_args()
    stage=Path(__file__).resolve().parent.parent
    return run(a.workspace,a.one_shot_out,stage,a.stage_sha256)

if __name__=="__main__":
    sys.exit(main())
