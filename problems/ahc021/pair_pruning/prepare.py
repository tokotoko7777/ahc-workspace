"""Generate disjoint AHC021 inputs, excluding the old and distributed seeds."""
import csv
import hashlib
import subprocess
import sys
from pathlib import Path

gen,distribution,out,*old=(Path(x).resolve() for x in sys.argv[1:])
excluded={int(x) for path in old for x in path.read_text().split()}
public=set(map(int,distribution.read_text().split()))
assert len(excluded)==62 and public==set(range(100))
spec=[]
for split,n in (("dev",10),("holdout",20),("smoke",6)):
    for i in range(n):
        seed=int.from_bytes(hashlib.sha256(f"ahc021/pair-pruning-v1/{split}/{i}".encode()).digest()[:8],"little")
        spec.append((split,seed))
used={s for _,s in spec}
assert len(used)==len(spec) and not used&(excluded|public)
out.mkdir(parents=True,exist_ok=True)
path=out/"seeds.txt"
path.write_text("".join(f"{s}\n" for _,s in spec))
subprocess.run([gen,"--dir",out/"in",path],check=True)
with (out/"cases.csv").open("w",newline="") as f:
    wr=csv.writer(f,lineterminator="\n")
    wr.writerow(("split","seed","filename","sha256"))
    seen=set()
    for i,(split,seed) in enumerate(spec):
        name=f"in/{i:04}.txt"
        raw=(out/name).read_bytes()
        assert sorted(map(int,raw.split()))==list(range(465))
        h=hashlib.sha256(raw).hexdigest()
        assert h not in seen
        seen.add(h)
        wr.writerow((split,seed,name,h))
print(f"{len(spec)} distinct cases outside {len(excluded)} prior / {len(public)} distributed seeds")
