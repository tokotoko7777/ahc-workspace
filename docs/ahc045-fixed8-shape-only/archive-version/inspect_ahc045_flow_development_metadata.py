#!/usr/bin/env python3
"""Inspect only existing AHC045 flow-development summary metadata, never dialogue or case bodies."""
import argparse
from collections import Counter
import csv
import hashlib
import io
import json
from pathlib import Path
import re
import tarfile

SHA=re.compile(r"^[a-f0-9]{64}$")
RAW_RUN=re.compile(r"^evidence/raw/([^/]+)/run\.json$")
CSV=re.compile(r"^evidence/results/([^/]+)\.csv$")
DEV_MANIFEST=re.compile(r"^evidence/dev/([^/]+)/manifest\.json$")
BARE_ARM=re.compile(r"^[A-Za-z0-9_-]+$")
PIN="b481ab2fd340ff60b11e0c9e4795f6e69335109daa927e9497fa1b2d43521688"
SOURCE={"current62":"6f5e8ce44d5d88474de6b424514e6709e328abf8e949ad6df9157781933be5db",
        "previous64":"82168da440d31b60f784c30980e011766f89a11beb83d918a20c95ecf3ab606d"}
BIN={"current62":"3a7c148c19a90430941dc8fa7c35b04c01d818382531742faa2136a8ac74967d",
     "previous64_formal":"157f9746f74edaa1a48cc3e42447cb63ad548234e00261b4b47518a18048a52d",
     "previous64_submit":"4f1a235b71d561c561bca874898d46983230652f64b2b691019a9cf5c37c4d25",
     "previous64_base_in_flow":"de622aa4e7b9565f6c1a6bb6cc2c010e5ceed7d0b5f4ef7e33099e85b0263c86",
     "flow_far":"67b3df03e86bcf7c1363915ae103d7bd6c8e687146717faaeba4f402998d9bd1",
     "flow_recut":"2406b78a8bd251aa4dbfd5025d2e81f17b15ee0777458bff988e01d2d64aca2c"}
TOOLS={"official/tester":"2dd8757088fd8e35080a0f23c71d49968b0f206290b16e70dc7a925fc362cf0b",
       "bin/solver_time":"a1097784d10e8f62656f4a8a259a3fd101eea4923e23e8269b9c6011c385bbf6"}

def valid_sha(v):
    return isinstance(v,str) and SHA.fullmatch(v) is not None
def sha(b):
    return hashlib.sha256(b).hexdigest()
def snapshot_rows(buf):
    pins={}
    for line in buf.decode("ascii").splitlines():
        dig,sp,path=line.partition("  ")
        assert sp=="  " and valid_sha(dig)
        path=path.removeprefix("./")
        name=path if path.startswith("evidence/") else "evidence/"+path
        assert name not in pins
        pins[name]=dig
    return pins

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("development_tar",type=Path)
    a=p.parse_args()
    path=a.development_tar
    assert path.stat().st_size==19641420
    with path.open("rb") as f:
        assert hashlib.file_digest(f,"sha256").hexdigest()==PIN
    names=set()
    allowed={}
    opened=Counter()
    with tarfile.open(path,mode="r|gz") as arc:
        for m in arc:
            name=m.name.removeprefix("./")
            assert name not in names
            names.add(name)
            which=("run_stamp" if RAW_RUN.fullmatch(name) else
                   "result_csv" if CSV.fullmatch(name) else
                   "public_dev_manifest" if DEV_MANIFEST.fullmatch(name) else
                   "snapshot_manifest" if name=="evidence/SNAPSHOT.sha256" else None)
            if which is None:
                continue
            assert m.isfile() and 0<=m.size<1024*1024
            with arc.extractfile(m) as f:
                buf=f.read(m.size+1)
            assert len(buf)==m.size
            allowed[name]=buf
            opened[which]+=1
    runs={RAW_RUN.fullmatch(n)[1]:json.loads(b) for n,b in allowed.items()
          if RAW_RUN.fullmatch(n)}
    tables={CSV.fullmatch(n)[1]:b for n,b in allowed.items() if CSV.fullmatch(n)}
    manifests={DEV_MANIFEST.fullmatch(n)[1]:b for n,b in allowed.items() if DEV_MANIFEST.fullmatch(n)}
    assert len(runs)==len(tables)==26 and runs.keys()==tables.keys()
    assert len(names)==3350
    pins=snapshot_rows(allowed["evidence/SNAPSHOT.sha256"])
    assert set(pins)==names-{"evidence/SNAPSHOT.sha256"}
    checked=sum(sha(data)==pins.get(name) for name,data in allowed.items() if name in pins)
    # A covered metadata member that disagrees with the archived checksum invalidates this audit.
    assert checked==sum(name in pins for name in allowed)
    reviewed_sources=[]
    for n in sorted(k for k in pins if k.startswith("evidence/src/") and k.endswith(".cpp")):
        dig=pins[n]
        reviewed_sources.append({"source_member":n,"source_sha_recorded":dig,
                                 "public_exact_source_class":[s for s,k in SOURCE.items() if k==dig]})
    assert len(reviewed_sources)>0

    per_run=[]
    arms={}
    full_meta=Counter()
    verified_dev_manifests=set()
    matched_by_kind=Counter({k:0 for k in BIN})
    header_fields=Counter()
    current=[]
    all_out_names={n for n in names if n.startswith("evidence/raw/") and n.endswith(".out.gz")}
    all_log_names={n for n in names if n.startswith("evidence/raw/") and n.endswith(".log.gz")}
    recorded_out_names=set()
    recorded_log_names=set()
    scope={
        "archive_traces_member_names_only":True,"raw_out_body_opens":0,
        "raw_log_body_opens":0,"input_body_opens":0,"source_body_opens":0,
        "solver_runs":0,"official_scorer_runs":0,
    }
    for trial,run in sorted(runs.items()):
        split=trial.split("-",1)[1]
        payload=manifests[split]
        assert run["manifest"]==sha(payload)
        verified_dev_manifests.add(split)
        mm=json.loads(payload)
        inputs={str(r["file"]):r for r in mm["rows"]}
        assert len(inputs)==len(mm["rows"])
        rr=csv.DictReader(io.StringIO(tables[trial].decode("utf-8"),newline=""))
        cols=("arm","file","l","input_sha","queries","final","late","output_sha","query_hash",
              "group_hash","eligible_small","core_q","tree_q","reserve")
        assert {"arm","file","l","input_sha","queries","final","late","output_sha","query_hash","group_hash"}<=set(rr.fieldnames)
        for field in cols:header_fields[field]+=field in rr.fieldnames
        seen=set()
        phase=Counter()
        grouped={}
        for row in rr:
            arm,i=row["arm"],row["file"]
            assert BARE_ARM.fullmatch(arm) and i.isdigit() and i in inputs and (i,arm) not in seen
            seen.add((i,arm))
            q=run.get(arm)
            assert valid_sha(q)
            im=inputs[i]
            raw_meta=im.get("meta",im)
            assert valid_sha(row["input_sha"]) and row["input_sha"]==im["sha256"]
            # The per-case manifest is summary metadata only. Don't infer Q if not recorded here.
            qcap=raw_meta.get("Q",raw_meta.get("q"))
            lim=raw_meta.get("L",raw_meta.get("l"))
            if lim is not None:
                assert int(lim)==int(row["l"])
            kind=next((k for k,v in BIN.items() if v==q),"not_frozen_binary_match")
            fields_valid=all(valid_sha(row[field]) for field in ("output_sha","query_hash","group_hash"))
            nf=int(row["final"]); nu=int(row["queries"]); pre=int(row["late"])
            assert nf==nu and 0<=nf<=400
            assert pre<0 or pre<=nf
            with_cap=qcap is not None
            if with_cap:assert nf<=int(qcap)
            rem=int(qcap)-nf if with_cap else None
            out_name=f"evidence/raw/{trial}/{i}-{arm}.out.gz"
            log_name=f"evidence/raw/{trial}/{i}-{arm}.log.gz"
            recorded_out_names.add(out_name)
            recorded_log_names.add(log_name)
            if kind=="current62":
                assert arm=="triple" and run.get("paired") is None and not run.get("count_to")
                assert all(run["files"].get(k)==val for k,val in TOOLS.items())
                assert fields_valid and with_cap and pre>=0 and lim is not None
                assert out_name in pins and out_name in names and log_name in pins and log_name in names
                current.append({"trial":trial,"file":i,"arm":arm,"M":int(raw_meta["M"]),"L":int(lim),
                                "Q":int(qcap),"recorded_final_q":nf,"recorded_late_q":pre,
                                "terminal_slack":rem,"output_sha":row["output_sha"],
                                "group_sha":row["group_hash"],"query_sha":row["query_hash"],
                                "public_input_id_sha":row["input_sha"],"member_name":out_name,
                                "member_compressed_sha_recorded":pins[out_name]})
            phase["rows"]+=1
            phase["all_3_sha_valid"]+=fields_valid
            phase["final_equals_queries"]+=1
            phase["late_defined"]+=pre>=0
            phase["has_manifest_Q_value"]+=with_cap
            phase["has_out_member"]+=out_name in names
            phase["has_log_member"]+=log_name in names
            phase["late_equals_final"]+=pre==nf
            phase["out_member_has_archive_sha"]+=out_name in pins
            phase["log_member_has_archive_sha"]+=log_name in pins
            phase["Lge5_with_post_slot"]+=rem is not None and rem>=1 and int(row["l"])>=5
            phase["Lge5_with_exactly1_post_slot"]+=rem==1 and int(row["l"])>=5
            nh=grouped.setdefault(arm,Counter())
            nh["rows"]+=1;nh["sent_final_field"]+=1;nh["late_field_value"]+=pre>=0
            nh["signature_fields"]+=fields_valid;nh["raw_members_present"]+=out_name in names
            nh["manifest_q"]+=with_cap
            nh["Lge5_with_post_slot"]+=rem is not None and rem>=1 and int(row["l"])>=5
            nh["Lge5_with_exactly1_post_slot"]+=rem==1 and int(row["l"])>=5
            arm_all=arms.setdefault(arm,{})
            info=arm_all.setdefault(q,{"kind":kind,"rows":0,"rows_Lge5_post_slot":0,"trials":set()})
            info["rows"]+=1;info["rows_Lge5_post_slot"]+=rem is not None and rem>=1 and int(row["l"])>=5
            info["trials"].add(trial)
            if kind in matched_by_kind:matched_by_kind[kind]+=1
        for k in grouped:
            grouped[k]=dict(grouped[k])
        entry={"trial":trial,"arm_binary_stamps":{k:run[k] for k in sorted(grouped)},
               "manifest_fields":sorted(next(iter(inputs.values()))),"manifest_sha256":run["manifest"],
               "tester_wrapper_public_equal":{k:run.get("files",{}).get(k)==val for k,val in TOOLS.items()},
               "paired":run.get("paired"),"shadow":run.get("shadow"),"count_to":run.get("count_to"),
               "metadata_rows":dict(phase),"metadata_per_arm":grouped}
        per_run.append(entry)
        full_meta.update(phase)
    for name,vers in arms.items():
        for sig,row in vers.items():
            row["trials"]=sorted(row["trials"])
    unique_current=len({x["public_input_id_sha"] for x in current})
    n=len(current)
    assert n==unique_current==matched_by_kind["current62"]
    cur_small=Counter({"rows":n,"distinct_input_sha":unique_current,
                       "Lge5":sum(x["L"]>=5 for x in current),
                       "atleast1_terminal_slack":sum(x["terminal_slack"]>=1 for x in current),
                       "exactly1_terminal_slack":sum(x["terminal_slack"]==1 for x in current),
                       "Lge5_atleast1_terminal_slack":sum(x["L"]>=5 and x["terminal_slack"]>=1 for x in current),
                       "Lge5_exactly1_terminal_slack":sum(x["L"]>=5 and x["terminal_slack"]==1 for x in current)})
    result={"scope":scope,"archive_sha256":PIN,"archive_size_bytes":path.stat().st_size,
            "all_member_names":len(names),"metadata_member_types_read":dict(opened),
            "snapshot_manifest_sha256":sha(allowed["evidence/SNAPSHOT.sha256"]),
            "snapshot_declared_members":len(pins),"snapshot_member_names_missing":len(set(pins)-names),
            "snapshot_metadata_members_hash_verified":checked,
            "public_frozen_sources":SOURCE,"public_frozen_binary_signatures":BIN,
            "recorded_cpp_source_digests":reviewed_sources,
            "run_manifest_matches":len(runs),"unique_matched_dev_manifests":len(verified_dev_manifests),
            "header_fields_present_in_tables":dict(header_fields),
            "summary_metadata_rows":dict(full_meta),"rows_by_public_exact_binary_class":dict(matched_by_kind),
            "exact_current_terminal_metadata":dict(cur_small),
            "exact_current_projection":current,
            "archive_out_members_total":len(all_out_names),"archive_log_members_total":len(all_log_names),
            "archive_out_members_not_joined_to_table":len(all_out_names-recorded_out_names),
            "archive_log_members_not_joined_to_table":len(all_log_names-recorded_log_names),
            "arms":arms,"trials":per_run}
    print(json.dumps(result,separators=(",",":"),sort_keys=True))

if __name__=="__main__":
    main()
