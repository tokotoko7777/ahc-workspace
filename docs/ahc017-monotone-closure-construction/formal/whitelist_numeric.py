#!/usr/bin/env python3
"""Durably retain official proof material only; never extract contestant source or traces."""
from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED
import hashlib,json,sys
from audit_preflight import O,S,F,B,M,R
official,target=map(Path,sys.argv[1:])
def sha(blob):return hashlib.sha256(blob).hexdigest()
z=official/'archive.zip'
assert sha(z.read_bytes())==B
with ZipFile(z) as archive, ZipFile(target,'w',compression=ZIP_DEFLATED,compresslevel=6) as keep:
    read={
       'standing-scores.csv':('ahc017//standings_scores.csv',R),
       'case-costs.csv':('ahc017//relative_results.csv',M),
    }
    for n,(ref,h) in read.items():
        raw=archive.read(ref)
        assert sha(raw)==h
        keep.writestr(n,raw)
    for n,h in {'seeds':S,'ranks':F,'tools.zip':O}.items():
        raw=(official/n).read_bytes()
        assert sha(raw)==h
        keep.writestr(n,raw)
    seeds=list(map(int,(official/'seeds').read_text().splitlines()))
    official_seed_ref=json.loads(archive.read('ahc017//data.json'))['seeds']['private']
    assert official_seed_ref==seeds
    keep.writestr('provider-seeds.json',json.dumps(official_seed_ref))
    for name in ('Cargo.lock','src/bin/gen.rs','src/lib.rs'):
        keep.writestr('provider-tools/'+name,archive.read('ahc017//tools/'+name))
    keep.writestr('identity.json',json.dumps(dict(complete_public_archive_sha256=B,
       verified_case_cost_sha256=M,verified_rank_scores_sha256=R,official_rank_json_sha256=F,official_tool_sha256=O,seed_sha256=S),indent=2)+'\n')
print(sha(target.read_bytes()),target)
