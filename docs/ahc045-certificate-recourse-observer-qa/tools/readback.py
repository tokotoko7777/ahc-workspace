#!/usr/bin/env python3
"""Read already captured artificial bytes only; no solver, process, oracle or scorer."""
from hashlib import sha256
import json
from pathlib import Path

root=Path(__file__).resolve().parents[1]/"evidence/wire"
trials=json.loads((root/"SUMMARY.json").read_text())
assert trials["regression"]=="pure_synthetic"
clean=cut=questions=cut_questions=total_files=0
for row in trials["cases"]:
    case=root/row["tag"]
    for name, item in row["raw"].items():
        reference=(case/"reference"/name).read_bytes()
        observer=(case/"observer"/name).read_bytes()
        assert reference==observer and len(reference)==item["bytes"]
        assert sha256(reference).hexdigest()==item["sha256"]
        total_files+=2
    a=(case/"reference/stderr.raw").read_bytes()
    b=(case/"observer/stderr.raw").read_bytes()
    prefixes=[x for x in b.splitlines(keepends=True) if x.startswith(b"AHC045OBS ")]
    assert b"".join(x for x in b.splitlines(keepends=True) if not x.startswith(b"AHC045OBS "))==a
    assert len(a)==row["old_stderr_bytes"] and len(b)==row["observer_stderr_bytes"]
    total_files+=2
    if row["cut"] is None:
        clean+=1;questions+=row["questions"]
        assert len(prefixes)==1 and json.loads(prefixes[0][len(b"AHC045OBS "):])==row["metrics"]
        assert row["ret"]==0 and b"!\n" in (case/"reference/stdout.raw").read_bytes().splitlines(keepends=True)
    else:
        cut+=1;cut_questions+=row["questions"]
        assert row["ret"]==1 and not prefixes and row["metrics"] is None
        assert b"!\n" not in (case/"reference/stdout.raw").read_bytes().splitlines(keepends=True)
assert (clean,cut,questions,cut_questions,total_files)==(3,2,1097,355,60)
print(f"artificial readback: {clean} completed, {cut} cut, {questions} complete questions, {cut_questions} cut prefix questions; {total_files} files")
