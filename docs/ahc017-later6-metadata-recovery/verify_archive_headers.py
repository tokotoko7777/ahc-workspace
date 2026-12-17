#!/usr/bin/env python3
"""Verify compressed archive identifiers and member headers only."""
from pathlib import Path, PurePosixPath
import hashlib
import json
import sys
import tarfile


root=Path(__file__).resolve().parent
cohort=json.loads((root/"COHORT_METADATA.json").read_text(encoding="utf-8"))
if len(sys.argv)!=3:
    sys.exit("usage: verify_archive_headers.py FINAL_ARCHIVE EVIDENCE_ARCHIVE")


def index(path,label):
    spec=cohort["archives"][label]
    with Path(path).open("rb") as f:
        s=hashlib.file_digest(f,"sha256").hexdigest()
    assert s==spec["sha256"] and Path(path).stat().st_size==spec["bytes"]
    headers={}
    total=0
    with tarfile.open(path,"r|gz") as tar:
        for m in tar:
            total+=1
            p=PurePosixPath(m.name)
            assert not p.is_absolute() and ".." not in p.parts
            if m.isfile():
                assert m.name not in headers
                headers[m.name]=m.size
    return headers,total


fin,n=index(sys.argv[1],"primary")
ev,k=index(sys.argv[2],"evidence")
rows=[]
for r in cohort["rows"]:
    i=r["id"]
    member=r["archive_plan_member"]
    # Original driver uses run/later/in; no file found under that shape in either archive.
    inp=[p for table in (fin,ev) for p in table if p.endswith(f"/later/in/{i}.txt")]
    out={s:{"name":r[s]["archive_member"],"bytes":fin[r[s]["archive_member"]],
             "recorded_sha256":r[s]["out_sha256"],"metadata_name":r[s]["run_meta_member"],
             "metadata_bytes":fin[r[s]["run_meta_member"]]} for s in ("old","hard")}
    for o in out.values():
        assert o["bytes"]>=2*r["M"]-1
    rows.append(dict(file=i,N=r["N"],M=r["M"],D=r["D"],K=r["K"],raw_input_member_candidates=inp,
                     planned_input=r["expected_original_input_relative"],previous_input_sha256=r["input_sha256"],
                     old=out["old"],hard=out["hard"],plan_name=member,plan_bytes=fin[member]))
assert len(rows)==6
print(json.dumps({"only_archive_headers_examined":True,"final_tar_members":n,"evidence_tar_members":k,
      "found_stdout_members":2*len(rows),"identified_input_members":sum(len(x["raw_input_member_candidates"]) for x in rows),
      "rows":rows},indent=2,ensure_ascii=False))
