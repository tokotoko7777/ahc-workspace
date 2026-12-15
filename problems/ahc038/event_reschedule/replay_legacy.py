#!/usr/bin/env python3
"""Retiming on already-frozen historical plans (not an end-to-end budget comparison)."""
import csv
import json
from pathlib import Path
import re
import subprocess
import sys
from time import perf_counter
from benchmark import replay,write,STATS

tools,work=map(lambda p:Path(p).resolve(),sys.argv[1:])
with (work/"cases.csv").open() as f:
    cases=[r for r in csv.DictReader(f) if r["cohort"]=="holdout"]
rows=[]
for c in cases:
    case=work/"in"/c["file"]
    original=work/(c["file"]+".legacy.out")
    raw=case.read_bytes()
    before=replay(raw,original.read_bytes())
    start=perf_counter()
    p=subprocess.run([work/"rewrite",original],input=raw,capture_output=True,check=True,timeout=3)
    secs=perf_counter()-start
    out=work/(c["file"]+".legacy-rewritten.out");out.write_bytes(p.stdout)
    r=replay(raw,p.stdout)
    assert before["events"]==r["events"]
    model=re.fullmatch(rb"Study = "+rb" ".join([rb"(\d+)"]*len(STATS))+rb"\s*",p.stderr)
    assert model is not None
    r.update(zip(STATS,map(int,model.groups()),strict=True))
    assert r["before"]==before["score"] and r["after"]==r["score"]<=r["anchors"]<=r["before"]
    official=subprocess.run([tools/"target/release/vis",case,out],cwd=work,
                            capture_output=True,check=True,timeout=18)
    assert f'Score = {r["score"]}'.encode() in (official.stdout.strip(),official.stderr.strip())
    r.update(seed=c["seed"],input_sha256=c["input_sha256"],seconds=round(secs,6))
    rows.append(r)
write(work/"legacy-rewritten.csv",rows)
summary={x:sum(r[x] for r in rows) for x in ("before","anchors","after","strict","groups","last_groups")}
summary.update(wins=sum(r["before"]>r["after"] for r in rows),n=len(rows),max_seconds=max(r["seconds"] for r in rows))
(work/"legacy-rewritten-summary.json").write_text(json.dumps(summary,indent=2)+"\n")
print(json.dumps(summary,indent=2))
