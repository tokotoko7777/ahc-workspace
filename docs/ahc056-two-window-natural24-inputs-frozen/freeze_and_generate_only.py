#!/usr/bin/env python3
"""One authorized input-only generation. Never calls the incumbent, scorer, or runner.execute."""
import csv
from datetime import datetime
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import types
import zipfile

WORKSPACE=Path(__file__).resolve().parent.parent
WORK=WORKSPACE/"ahc056_two_window_natural24_frozen_20261217"
R=WORKSPACE/"ahc056_two_window_gate_runner_20261217/checkpoints/publish-git/ahc056-two-window-coverage-runner"
P=WORKSPACE/"ahc056_two_window_gate_design_20261217/checkpoints/publish-git/ahc056-two-window-coverage-predeclared"
BASELINE=WORKSPACE/"ahc056_capacity_formal_20261217/publish/ahc056-capacity-formal/source/new.cpp"
ORIGIN=WORKSPACE/"ahc056_live_state_20261216"
TOOLS=ORIGIN/"tools"
ZIP=TOOLS/"official.zip"
GEN=TOOLS/"tools/target/release/gen"
HISTORY=ORIGIN/"checkpoints/ahc056-branch-aware-replay-formal/official-tool-hashes.json"
HISTORY_READBACK=ORIGIN/"formal/readback/ahc056-branch-aware-replay-formal/official-tool-hashes.json"
RUN=WORK/"capture"
STAGE=WORK/"checkpoints/publish-git/ahc056-two-window-natural24-inputs-frozen"
FROZEN_GEN="daddb308f81f25875e2ea155d47830533dfb0c7508a694cc60f6e85b814e3c84"
FROZEN_RUNNER="d310a0f808bb290b2ab6c859077eab25ce6782e9c762415c979cad8e537bdb3b"
FROZEN_RUNNER_MANIFEST="b27c1ba93857a40ab0ac110ac8b405d2d8ebc0ff010bf71ffdae59cf98ba9d41"
FROZEN_REVIEWED_LEDGER="95e6fdcda13405a36b95c136532108de03097a698f26d5ea8e02ea85d816f264"
HISTORY_HASH="7c736644507c0616fbfa45951cd66f1269f561fa45a794ee340ff9856e0426b6"
sys.path.insert(0,str(R))
import reference
import runner


def now():
    return datetime.now().astimezone().isoformat(timespec="microseconds")


def artifact_hashes():
    assert os.sched_getaffinity(0)=={8}
    assert runner.verify_proposal(P)==P
    assert runner.sha(R/"SHA256SUMS")==FROZEN_RUNNER_MANIFEST
    for row in (R/"SHA256SUMS").read_text().splitlines():
        digest,file=row.split()
        assert Path(file).is_relative_to(".") and ".." not in Path(file).parts
        assert runner.sha(R/file)==digest,file
    assert runner.sha(R/"runner.py")==FROZEN_RUNNER
    assert runner.sha(R/"LEDGER_PREVIEW.json")==FROZEN_REVIEWED_LEDGER
    preview,old_set=runner.read_ledger(R/"LEDGER_CATALOG.json",WORKSPACE)
    assert preview==json.loads((R/"LEDGER_PREVIEW.json").read_text()) and preview["official_count"]==2000
    assert len(old_set)==3490 and len(preview["sources"])==146
    # Re-enumerate entire eligible old/new development seed inventories before issuing a new seed.
    known={x["source"] for x in preview["sources"]}
    dirs=("joint_label_routes_20261217","capacity_confirmation_20261217","live_state_20261216",
          "one_gap_20261216","slack_route_20261217","stationary_probe_20261217")
    for d in dirs:
        for pattern in ("dev/*/seed.txt","checkpoints/*/manifests/*generated-seeds.txt","publication/excluded/*.txt"):
            for f in (WORKSPACE/("ahc056_"+d)).glob(pattern):
                assert str(f.relative_to(WORKSPACE)) in known,("new old-ledger source",f)
    for f in (WORKSPACE/"ahc056_context_symbol_20261217/run").glob("*/seeds.txt"):
        assert str(f.relative_to(WORKSPACE)) in known,("new old-ledger source",f)
    assert runner.sha(BASELINE)==runner.INCUMBENT_SHA and runner.sha(GEN)==FROZEN_GEN
    assert runner.sha(HISTORY)==runner.sha(HISTORY_READBACK)==HISTORY_HASH
    h=json.loads(HISTORY.read_text())
    assert runner.sha(ZIP)==h["official_tool_zip_sha256"]==runner.OFFICIAL_ZIP_SHA
    assert h["gen_sha256"]==FROZEN_GEN
    basis={}
    with zipfile.ZipFile(ZIP) as z:
        names=[n for n in z.namelist() if n.startswith("tools/src/") and not n.endswith("/")]+[
            "tools/Cargo.toml","tools/Cargo.lock"]
        assert len(names)==5
        for name in names:
            digest=hashlib.sha256(z.read(name)).hexdigest()
            assert runner.sha(TOOLS/name)==digest,name
            basis[name]=digest
    return preview,old_set,basis


def main():
    assert sys.argv[1:]==["--approved-inputs-only"] and not RUN.exists() and not STAGE.exists()
    preview,old_set,basis=artifact_hashes()
    preflight=now()
    runner.freeze(types.SimpleNamespace(explicit_parent_go=True,proposal_dir=P,catalog=R/"LEDGER_CATALOG.json",
        workspace=WORKSPACE,reviewed_ledger=R/"LEDGER_PREVIEW.json",baseline=BASELINE,official_zip=ZIP,gen=GEN,
        gen_sha=FROZEN_GEN,run_dir=RUN))
    seal=json.loads((RUN/"SEAL.json").read_text())
    assert seal["seeds_sha"]==runner.sha(RUN/"seeds.txt")
    frozen=runner.read_seed_file(RUN/"seeds.txt","tokens")
    assert len(frozen)==len(set(frozen))==24 and not old_set&set(frozen)
    assert frozen==[x["seed"] for x in seal["case_rows"]]
    runner.declare_once(RUN/"GEN_ONLY_ATTEMPT")
    start=now()
    print("official_gen_start",start,flush=True)
    with (RUN/"generated.csv").open("xb") as stdout,(RUN/"gen.err").open("xb") as stderr:
        done=subprocess.run([GEN,RUN/"seeds.txt","-d",RUN/"inputs","-v"],stdin=subprocess.DEVNULL,
                            stdout=stdout,stderr=stderr,timeout=20,check=True)
    ended=now()
    assert done.returncode==0
    with (RUN/"generated.csv").open(newline="") as f:
        rows=list(csv.DictReader(f))
    assert set(rows[0])>={"file","seed","N","K","T","X"} and len(rows)==24
    assert [int(x["seed"]) for x in rows]==frozen
    paths=[];digests=[];metadata=[]
    for i,row in enumerate(rows):
        f=row["file"]
        assert f==f"{i:04d}",("official file order",i,f)
        data=RUN/"inputs"/(f+".txt")
        assert data.is_file() and not data.is_symlink()
        n,k,T,_,_,visits=reference.parsed_input(data)
        X=visits[-1]
        assert [int(row[x]) for x in ("N","K","T","X")]==[n,k,T,X]
        digest=runner.sha(data)
        paths.append(data);digests.append(digest)
        metadata.append(dict(index=i,stream_counter=seal["case_rows"][i]["counter"],seed=frozen[i],
                             file=f,N=n,K=k,T=T,X=X,input_sha256=digest))
    assert len(set(digests))==24 and set((RUN/"inputs").iterdir())==set(paths)
    STAGE.mkdir(exist_ok=False)
    (STAGE/"inputs").mkdir()
    for data in paths: shutil.copy2(data,STAGE/"inputs"/data.name)
    for file in ("seeds.txt","generated.csv","gen.err"):
        shutil.copy2(RUN/file,STAGE/file)
    shutil.copy2(Path(__file__),STAGE/"freeze_and_generate_only.py")
    shutil.copy2(R/"LEDGER_PREVIEW.json",STAGE/"LEDGER_PREVIEW.json")
    with (STAGE/"INPUT_MANIFEST.csv").open("x",newline="") as s:
        o=csv.DictWriter(s,fieldnames=list(metadata[0]),lineterminator="\n")
        o.writeheader();o.writerows(metadata)
    meta={
        "authority":"freeze and invoke official gen once; never run incumbent, candidate, or scorer",
        "seed_recipe":runner.SEED_DOMAIN,
        "old_seed_sources":len(preview["sources"]),"old_distinct_seeds":len(old_set),
        "historic_official_seed_sha256":runner.OFFICIAL_LIST_SHA,
        "historic_official_seed_count":preview["official_count"],
        "frozen_candidate_natural_count":len(frozen),"official_gen_invocations":1,
        "duplicate_seed_count":0,"old_seed_overlap_count":0,"duplicate_input_sha_count":0,
        "all_input_metadata_independently_verified":True,"old_or_scorer_invocations":0,
        "formal_inputs_opened":False,"git_write":False,"cpu_pin":[8],
        "preflight_jst":preflight,"gen_start_jst":start,"gen_exit_jst":ended,"verified_jst":now(),
        "source":"https://img.atcoder.jp/ahc056/zUbWUSnS.zip",
        "official_zip_sha256":runner.OFFICIAL_ZIP_SHA,"gen_sha256":FROZEN_GEN,
        "independent_historical_tool_hash_manifest_sha256":HISTORY_HASH,"extracted_source_bytes_match":basis,
        "old_source_sha256":runner.INCUMBENT_SHA,"predeclared_sha256":runner.PROTOCOL_SHA,
        "runner_sha256":FROZEN_RUNNER,"runner_manifest_sha256":FROZEN_RUNNER_MANIFEST,
        "reviewed_ledger_sha256":FROZEN_REVIEWED_LEDGER,
        "seal_sha256":runner.sha(RUN/"SEAL.json"),
        "seed_file_sha256":runner.sha(STAGE/"seeds.txt"),"generated_csv_sha256":runner.sha(STAGE/"generated.csv"),
        "input_manifest_csv_sha256":runner.sha(STAGE/"INPUT_MANIFEST.csv"),
        "concatenated_input_bytes_sha256":hashlib.sha256(b"".join(p.read_bytes() for p in paths)).hexdigest(),
    }
    runner.dump(STAGE/"FREEZE_READBACK.json",meta,True)
    print(json.dumps(meta,sort_keys=True),flush=True)


if __name__=="__main__":
    main()
