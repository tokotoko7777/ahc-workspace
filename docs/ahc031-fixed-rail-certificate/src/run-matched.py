#!/usr/bin/env python3
"""Development fixtures only. Match the official tool and independent score."""
import csv, re, subprocess, sys
from pathlib import Path

work=Path(sys.argv[1]).resolve()
root=Path(__file__).resolve().parent.parent
source=root.parent/"ahc031-joint-rail-wedge"
sys.path.insert(0,str(source/"src"))
from benchmark import replay,sha
out=work/"run"/"certificate-matched"
out.mkdir(exist_ok=True)
fields="old final avail screened masks tape skipped fit_all fit_prune dp_cells_all dp_cells_prune days cpu_common_us cpu_all_us cpu_prune_us".split()
records=[]
for typ in ("natural","tight","dense"):
    name="wedge-"+typ
    for r in csv.DictReader((source/"results"/(name+"-capture.csv")).open()):
        key=r["file"]
        data=work/"run"/name/"in"/(key+".txt")
        before=source/"results"/(name+"-reference")/(key+".out")
        after=out/(typ+"-"+key+".out")
        buf=data.read_bytes()
        assert sha(buf)==r["sha"] and sha(before.read_bytes())==r["raw_sha"]
        line=subprocess.check_output([work/"build"/"fixed-rail-envelope-matched",data,before,after],text=True)
        scores=dict(zip(fields,map(int,line.strip().split(",")),strict=True))
        judge=subprocess.run([work/"build"/"vis",data,after],cwd=out,check=True,capture_output=True)
        val=after.read_bytes(); q=replay(buf,val)
        m=re.search(rb"Score = (\d+)",judge.stdout+judge.stderr)
        assert m and int(m[1])==q["score"]==scores["final"]<=scores["old"]==int(r["score"])
        records.append(dict(kind=typ,case=key,seed=int(r["seed"]),sha=r["sha"],**scores,
                            old_area=int(r["area"]),final_area=q["area"],after_sha=sha(val)))
writer=csv.DictWriter(sys.stdout,fieldnames=list(records[0]),lineterminator="\n")
writer.writeheader()
writer.writerows(records)
