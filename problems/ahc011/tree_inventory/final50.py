#!/usr/bin/env python3
"""Verify the selected solver on 50 further untouched official-generate cases."""
import csv,json,subprocess,sys
from collections import Counter
from pathlib import Path
from benchmark import check,sha
gen,vis,exe,seedfile,out=[Path(x).resolve() for x in sys.argv[1:6]]
seeds=[int(i)for i in seedfile.read_text().split()]
assert len(seeds)==50 and sorted(Counter(x%5 for x in seeds).values())==[10]*5 and len(set(seeds))==50
out.mkdir(parents=True,exist_ok=True)
if (out/"scores.csv").exists():raise ValueError("directory already scored")
subprocess.run([gen,seedfile],cwd=out,check=True,timeout=10)
md=dict(gen=sha(gen.read_bytes()),vis=sha(vis.read_bytes()),solver=sha(exe.read_bytes()),inputs={})
fields=("fallback goal_peak goal_near goals_seen full_seen goals_kept full_attempts attempts legal_restorations legal_full "
        "parity_fixes move_fail reach_fail time_fail lower_bound best_full_k target_ms flex_switches flex_parities").split()
total=matches=0
maxms=0.
with (out/"scores.csv").open("w",newline="") as f:
    w=csv.writer(f);w.writerow(["seed","score","n","T","S","full","K","solver_ms","output_sha256",*fields])
    for i,seed in enumerate(seeds):
        p=out/"in"/f"{i:04}.txt";md["inputs"][str(seed)]=sha(p.read_bytes())
        q,ms,d,h=check(vis,exe,p,out/"answer.txt")
        assert q[1]==seed%5+6
        w.writerow([seed,*q,ms,h,*[d.get(k,"") for k in fields]]);f.flush()
        total+=q[0];matches+=q[4];maxms=max(maxms,ms)
        if (i+1)%10==0:print(i+1,total,matches,maxms,flush=True)
md.update(cases=len(seeds),complete=matches,sum=total,max_solver_ms=maxms)
(out/"manifest.json").write_text(json.dumps(md,indent=2)+"\n")

