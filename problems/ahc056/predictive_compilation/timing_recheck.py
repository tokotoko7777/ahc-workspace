#!/usr/bin/env python3
"""After an audit, retest each arm's longest four observations sequentially."""
import argparse,csv,json
from pathlib import Path
from bench import evaluate
p=argparse.ArgumentParser()
p.add_argument("vis",type=lambda x:Path(x).resolve())
p.add_argument("audit",type=lambda x:Path(x).resolve())
p.add_argument("--arm",action="append",default=[])
a=p.parse_args()
folder=a.audit/"serial-timing"
folder.mkdir(exist_ok=True)
rows=list(csv.DictReader((a.audit/"ordered.csv").open()))
meta={r["file"]:int(r["X"]) for r in csv.DictReader((a.audit/"regenerated.csv").open())}
out=[]
for e in a.arm:
    arm,exe=e.split(":",1)
    chosen=sorted((r for r in rows if r["arm"]==arm),key=lambda r:float(r["solver_seconds"]),reverse=True)[:4]
    for r in chosen:
        i=r["file"]
        ree=evaluate(a.vis,Path(exe).resolve(),a.audit/"inputs"/(i+".txt"),folder/"solver.out",meta[i])
        out.append(dict(arm=arm,case=i,audit_raw=int(r["score"]),serial_raw=ree[0],
             audit_seconds=float(r["solver_seconds"]),serial_seconds=float(ree[6])))
assert len(out)==4*len(a.arm)
print(json.dumps(out,indent=2))
