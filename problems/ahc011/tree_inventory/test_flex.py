#!/usr/bin/env python3
"""Use the same board and move parsing as the primary A/B; arms are V1 and flex V2."""
import csv,json,subprocess,sys
from pathlib import Path
from benchmark import check,sha
def main():
    gen,vis,v1,v2,profile,out=[Path(x).resolve() for x in sys.argv[1:7]]
    if (out/"scores.csv").exists():raise ValueError("use a new output directory")
    arms={"v1":v1,"flex":v2}
    out.mkdir(parents=True,exist_ok=True)
    manifest=dict(gen=sha(gen.read_bytes()),vis=sha(vis.read_bytes()),bins={k:sha(v.read_bytes()) for k,v in arms.items()},inputs={})
    fields=("fallback goal_peak goal_near goals_seen full_seen goals_kept full_attempts attempts legal_restorations legal_full parity_fixes "
            "move_fail reach_fail time_fail lower_bound best_full_k target_ms flex_switches flex_parities").split()
    with (out/"scores.csv").open("w",newline="") as f:
        w=csv.writer(f);w.writerow(["split","seed","arm","score","n","T","S","full","K","solver_ms","output_sha256",*fields])
        for group in ("dev","holdout"):
            seed=profile/(group+"-seeds.txt")
            folder=out/group;folder.mkdir(exist_ok=True)
            subprocess.run([gen,seed],cwd=folder,check=True,timeout=10)
            for i,s in enumerate(map(int,seed.read_text().split())):
                inp=folder/"in"/f"{i:04}.txt";manifest["inputs"][str(s)]=sha(inp.read_bytes())
                ret={}
                for k in (list(arms) if i%2==0 else list(arms)[::-1]):
                    ans=folder/f"{i:04}-{k}.out"
                    q,ms,d,h=check(vis,arms[k],inp,ans)
                    w.writerow([group,s,k,*q,ms,h,*[d.get(x,"") for x in fields]]);f.flush()
                    ret[k]=(q[0],q[-1])
                print(group,s,ret,flush=True)
    (out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
if __name__=="__main__":
    main()
