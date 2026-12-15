#!/usr/bin/env python3
"""Compare the same deterministic 160 beam steps with and without extra hash assertions."""
import csv
from pathlib import Path
import re
import subprocess
import sys
from time import perf_counter
from benchmark import replay,sha,write

tools,work=map(lambda x:Path(x).resolve(),sys.argv[1:])
with (work/"cases.csv").open() as f:
    dev=[r for r in csv.DictReader(f) if r["cohort"]=="dev"]
rows=[]
for i,c in enumerate(dev):
    path=work/"in"/c["file"]
    raw=path.read_bytes()
    assert sha(raw)==c["input_sha256"]
    outputs=[]
    for name in (("checked","unchecked") if i%2==0 else ("unchecked","checked")):
        start=perf_counter()
        q=subprocess.run([work/name],input=raw,capture_output=True,check=True,timeout=20)
        seconds=perf_counter()-start
        r=replay(raw,q.stdout)
        model=re.fullmatch(rb"Study = (\d+)( \d+){9}\s*",q.stderr)
        assert model and int(model[1])==r["score"]
        rows.append(dict(seed=c["seed"],arm=name,seconds=round(seconds,6),score=r["score"],
                         output_sha256=r["output_sha256"]))
        outputs.append(q.stdout)
    assert outputs[0]==outputs[1]
    f=work/"speed-check.out"
    f.write_bytes(outputs[0])
    q=subprocess.run([tools/"target/release/vis",path,f],cwd=work,capture_output=True,check=True,timeout=18)
    assert f"Score = {r['score']}".encode() in (q.stdout.strip(),q.stderr.strip())
write(work/"hash-speed.csv",rows)
for name in ("checked","unchecked"):
    print(name,sum(r["seconds"] for r in rows if r["arm"]==name))
print("All fixed-work outputs byte-identical; official and independent scores agree")
