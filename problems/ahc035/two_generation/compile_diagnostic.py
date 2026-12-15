#!/usr/bin/env python3
"""Retest full runtime under equal compiler flags on the existing bare cohort."""
import argparse
import csv
import json
from pathlib import Path
from statistics import median
from benchmark import replay, run

p=argparse.ArgumentParser()
p.add_argument("tester",type=Path)
p.add_argument("work",type=Path)
a=p.parse_args()
work=a.work.resolve()
tester=a.tester.resolve()
sources=("prior","candidate_O3","prior_pragma","bare")
records=[]
with (work/"cases.csv").open() as f:
    cases=[r for r in csv.DictReader(f) if r["cohort"]=="bare"]
for ordinal,r in enumerate(cases):
    data=(work/"in"/r["file"]).read_bytes()
    row=[]
    for j in range(4):
        k=sources[(ordinal+j)%4]
        out,err,sec=run(tester,work/k,data)
        result=replay(data,out)
        assert err.strip()==f'Score = {result["score"]}'.encode()
        assert result["masks_sha256"]==r["official_masks_sha256"]
        row.append(dict(seed=r["seed"],arm=k,seconds=round(sec,6),
                        score=result["score"],output_sha256=result["output_sha256"]))
    assert len({x["output_sha256"] for x in row})==1
    records.extend(row)
with (work/"compile-diagnostic.csv").open("w",newline="") as f:
    w=csv.DictWriter(f,list(records[0]),lineterminator="\n")
    w.writeheader();w.writerows(records)
summary={}
for k in sources:
    values=[x["seconds"] for x in records if x["arm"]==k]
    summary[k]=dict(n=len(values),median_time=median(values),max_time=max(values))
(work/"compile-diagnostic.json").write_text(json.dumps(summary,indent=2)+"\n")
print(json.dumps(summary,indent=2))
