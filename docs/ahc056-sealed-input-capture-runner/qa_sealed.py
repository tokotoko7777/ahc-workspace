#!/usr/bin/env python3
"""Artificial dispatch and all-failure QA. No real parent or compiler starts."""
import argparse
import ast
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
from unittest.mock import patch

import sealed_capture as c


def rejected(f):
    try:f()
    except (ValueError,FileExistsError,FileNotFoundError):return
    raise AssertionError("unexpected pass")


def cases():
    return [dict(index=i,seed=7000+i,sha=f"{i+1:064x}",name=f"{i:04d}") for i in range(c.N)]


def verify_rows(work):
    inputs=cases()
    rows=c.initial(inputs)
    assert c.gates(rows)["denominator"]==24
    assert not c.gates(rows)["advance_to_fixed_only"]
    require_fail=c.initial(inputs)
    states=("capture_incumbent_failed","structure_failed","verify_failed","incomplete",
            "legal_nonshortest","not_run")
    for i,r in enumerate(require_fail):
        r["case_status"]=states[i%len(states)]
        r["reason"]="synthetic failure or missing"
    frozen=work/"synthetic_dispatch_raw"
    frozen.mkdir(exist_ok=False)
    c.write_progress(frozen,require_fail)
    summary=c.gates(require_fail)
    summary["stop_reason"]="synthetic collection, no capture"
    c.atomic_json(frozen/"SUMMARY.json",summary)
    c.atomic_json(frozen/"RESULTS_SHA256.json",c.payload_map(frozen))
    got=c.output_readback(frozen,inputs,synthetic_dispatch_metadata=True)
    assert got==summary and len(got["status_counts"])==6 and sum(got["status_counts"].values())==24
    rejected(lambda:c.gates(require_fail[:-1]))
    rejected(lambda:c.gates(require_fail[:-1]+[require_fail[0]]))
    for i,row in enumerate(rows):
        row.update(case_status="verified_shortest",replay_status="shortest",verifier_status="all_positives_match",
                   G_case=i<8,F_case=i<6,L_case=i<3,pair_screen_complete=i<20)
    assert c.gates(rows)["advance_to_fixed_only"]
    for position,key in ((2,"L_case"),(5,"F_case"),(19,"pair_screen_complete")):
        save=rows[position][key]
        rows[position][key]=False
        assert not c.gates(rows)["advance_to_fixed_only"]
        rows[position][key]=save
    rows[-1]["case_status"]="verify_failed"
    assert not c.gates(rows)["advance_to_fixed_only"] and c.gates(rows)["denominator"]==24
    with tempfile.TemporaryDirectory() as temp:
        temp=Path(temp)
        fake=temp/"forgery"
        fake.mkdir()
        c.write_progress(fake,require_fail)
        c.atomic_json(fake/"SUMMARY.json",summary)
        p=fake/"CASES.csv"
        p.write_text(p.read_text().replace("synthetic failure or missing","tampered",1))
        c.atomic_json(fake/"RESULTS_SHA256.json",c.payload_map(fake))
        rejected(lambda:c.output_readback(fake,inputs,synthetic_dispatch_metadata=True))
        bad_case=inputs.copy()
        bad_case[2]={**bad_case[2],"sha":"f"*64}
        rejected(lambda:c.output_readback(frozen,bad_case,synthetic_dispatch_metadata=True))
        g=temp/"job_order"
        g.mkdir()
        c.write_progress(g,require_fail)
        c.atomic_json(g/"SUMMARY.json",summary)
        c.atomic_json(g/"PARENT_CAPTURE_BOUNDARY.json",{"seal":c.SEAL,"count":24,"baseline_phase":require_fail})
        J=lambda name:dict(kind=name,index=0,launched=True,return_code=0)
        commands=(J("capture_incumbent"),J("structure"))
        def job_log(entries):
            (g/"JOBS.jsonl").write_text("".join(json.dumps(entry)+chr(10) for entry in entries))
            c.atomic_json(g/"RESULTS_SHA256.json",c.payload_map(g))
        job_log(commands)
        assert c.output_readback(g,inputs)==summary
        job_log(tuple(reversed(commands)))
        rejected(lambda:c.output_readback(g,inputs))
        job_log((commands[0],*commands))
        rejected(lambda:c.output_readback(g,inputs))
    return {"synthetic_failure_rows":24,"failure_classes":6,"all_missing_blocks_adoption":True,
            "too_few_geometric_hits_blocks_adoption":True,"rehash_does_not_hide_forged_CSV":True,
            "mismatched_sealed_case_rejected":True,"sparse_or_duplicate_rows_rejected":True,
            "structure_before_parent_boundary_rejected":True,"duplicate_parent_in_raw_job_log_rejected":True}


def no_dispatch(*a,**k):
    raise AssertionError("a readback or artificial test tried to launch a process")


def verify_dispatch():
    ast_tree=ast.parse(Path(c.__file__).read_text())
    names=[]
    for n in ast.walk(ast_tree):
        if isinstance(n,ast.Import):names.extend(a.name for a in n.names)
        if isinstance(n,ast.ImportFrom):names.append(n.module)
    assert "runner" not in names and "reference" not in names
    calls=[node for node in ast.walk(ast_tree) if isinstance(node,ast.Call)
           and isinstance(node.func,ast.Attribute) and isinstance(node.func.value,ast.Name)
           and node.func.value.id=="subprocess"]
    assert [node.func.attr for node in calls]==["Popen"]
    with tempfile.TemporaryDirectory() as temp:
        t=Path(temp)
        global_once=t/"seal.once"
        own_1=t/"first"
        own_2=t/"second"
        c.claim_once(global_once,str(own_1))
        rejected(lambda:c.claim_once(global_once,str(own_2)))
        assert not own_2.exists() and global_once.read_text().strip()==str(own_1)
        trial={"index":0,"seed":7000,"name":"0000","sha":c.sha256(b"synthetic\n").hexdigest()}
        (t/"inputs").mkdir()
        (t/"inputs/0000.txt").write_bytes(b"synthetic\n")
        leaf=t/"captures/0000";leaf.mkdir(parents=True)
        c.claim_once(leaf/"PARENT_ONCE","once in artificial dispatcher")
        s=c.CaptureJobs(t,[trial])
        commands={name:s.spec(name,None if name.startswith("build") else 0)[0]
                  for name in ("build_incumbent","build_structure","capture_incumbent")}
        (leaf/"incumbent.out").write_text("synthetic output placeholder\n")
        commands["structure"]=s.spec("structure",0)[0]
        (leaf/"structure.json").write_text("{}\n")
        commands["verify"]=s.spec("verify",0)[0]
        assert set(commands)==c.KINDS
        assert commands["build_incumbent"][:2]==[Path("/usr/bin/g++"),"-std=gnu++23"]
        assert commands["build_structure"][:2]==[Path("/usr/bin/g++"),"-std=gnu++23"]
        assert commands["capture_incumbent"]==[t/"incumbent"]
        assert commands["structure"][:2]==[t/"coverage","--natural-case"]
        assert commands["verify"][:3]==[c.sys.executable,"-B",t/"sources/reference.py"]
        rejected(lambda:s.spec("create_input",0))
        rejected(lambda:s.spec("arbitrary",0))
        rejected(lambda:s.spec("capture_incumbent",0))
    with patch("subprocess.Popen",side_effect=no_dispatch):
        rejected(lambda:c.capture(SimpleNamespace(approved_capture_and_structure_only=False)))
    return {"whitelist_exact_five":True,"no_runner_dependency":True,"unknown_job_rejected":True,
            "no_go_exits_before_capture":True,"global_lease_for_alternate_output_rejected":True,
            "individual_stdout_second_attempt_rejected":True}


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--out-dir",type=Path,default=Path("results"))
    root=p.parse_args().out_dir
    root.mkdir(parents=True,exist_ok=True)
    with patch("subprocess.Popen",side_effect=no_dispatch):
        report={"synthetic_only":True,"denominator_and_readback":verify_rows(root),"dispatch":verify_dispatch()}
    c.atomic_json(root/"QA_SUMMARY.json",report)
    print(json.dumps(report,sort_keys=True))


if __name__=="__main__":
    main()
