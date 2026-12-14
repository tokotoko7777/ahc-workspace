#!/usr/bin/env python3
"""Score one frozen solver on the 100 input copies in the official tools.zip."""
import csv,json,sys
from pathlib import Path
from benchmark import compare, sha

def main():
    vis,inpdir,seedfile,solver,out=[Path(x).resolve() for x in sys.argv[1:6]]
    seeds=[int(x) for x in seedfile.read_text().split()]
    files=sorted(inpdir.glob("*.txt"))
    if seeds!=list(range(100)) or [x.name for x in files]!=[f"{i:04}.txt" for i in range(100)]:
        raise ValueError("not official seed 0-99 input set")
    out.mkdir(parents=True,exist_ok=True)
    if (out/"scores.csv").exists():raise ValueError("use a new output directory")
    manifest={"vis":sha(vis.read_bytes()),"solver":sha(solver.read_bytes()),"inputs":{}}
    field="left right raw_left raw_right best_flips_left best_flips_right iters_left iters_right accepted_left accepted_right patches_left patches_right patch_left patch_right pick_left pick_right".split()
    sums=0;peak=0.;peak_id=None
    with (out/"scores.csv").open("w",newline="") as f:
        w=csv.writer(f)
        w.writerow(["seed","score","L1","L2","solver_ms","output_sha256",*field])
        for s,p in zip(seeds,files,strict=True):
            b=p.read_bytes()
            if len(b.splitlines())!=30 or not all(len(row)==30 for row in b.splitlines()):
                raise ValueError("unrecognized board format")
            manifest['inputs'][str(s)]=sha(b)
            got,l1,l2,ms,digest,d=compare(vis,solver,b,p,out/'answer.txt')
            w.writerow([s,got,l1,l2,ms,digest,*[d[x] for x in field]])
            f.flush()
            sums+=got
            if ms>peak:peak=ms;peak_id=s
            if (s+1)%10==0:
                print(f"{s+1}/100 legal and equal; subtotal={sums}; peak_ms={peak}",flush=True)
    manifest.update(cases=100,score_sum=sums,max_solver_ms=peak,max_time_seed=peak_id)
    (out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
if __name__=="__main__":
    main()

