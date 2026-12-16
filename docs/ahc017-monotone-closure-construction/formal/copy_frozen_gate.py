#!/usr/bin/env python3
import hashlib,json,shutil,sys
from pathlib import Path
source,gate,target=map(Path,sys.argv[1:])
bind=source/'FROZEN_SOURCE_AND_BUILD.txt'
raw=bind.read_bytes()
q=json.loads(gate.read_text())
assert q["passed"] and all(q["rules"].values()) and q["source_build_manifest_sha"]==hashlib.sha256(raw).hexdigest()
target.mkdir(parents=True,exist_ok=True)
for left,right in ((bind,target/bind.name),(bind,target/'FROZEN_GATE_PASS'),(gate,target/'GATE.json')):
    if right.exists():assert right.read_bytes()==left.read_bytes()
    else:shutil.copyfile(left,right)
