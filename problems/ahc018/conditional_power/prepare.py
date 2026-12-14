"""Generate fixed train/dev/holdout/(strict) smoke cohorts, outside all older seeds."""
import csv
import hashlib
from pathlib import Path
import subprocess
import sys

gen, system, root, *prior = map(lambda s: Path(s).resolve(), sys.argv[1:])
costs=(1,2,4,8,16,32,64,128)
group=[]
for split,count in (("train",12),("dev",4),("holdout",8),("smoke",1)):
    for c in costs:
        for i in range(count):
            name=f"ahc018/conditional-power-v1/{split}/{c}/{i}"
            s=int.from_bytes(hashlib.sha256(name.encode()).digest()[:8],"little")
            group.append((split,s,c))
official=system.read_bytes()
assert hashlib.sha256(official).hexdigest()=="3bbc58026730d18fcb0e03ead929ab2afb6f9f0c5eb7f0c10ac44df4e6b84a3f"
old=set()
for p in prior:
    with p.open() as f: old.update(int(row["seed"]) for row in csv.DictReader(f))
used={s for _,s,_ in group}
assert len(used)==len(group) and not (used & (set(map(int,official.split())) | old | set(range(100))))
root.mkdir(parents=True,exist_ok=True)
seeds=root/"seeds.txt"
seeds.write_text("".join(f"{s} 0 0 {c}\n" for _,s,c in group))
subprocess.run([gen,seeds],cwd=root,check=True)
with (root/"cases.csv").open("w",newline="") as f:
    wr=csv.writer(f,lineterminator="\n")
    wr.writerow(("split","seed","c","case","water","houses","sha256"))
    for i,(split,s,c) in enumerate(group):
        name=f"in/{i:04}.txt"
        raw=(root/name).read_bytes()
        n,w,k,cc=map(int,raw.splitlines()[0].split())
        assert n==200 and c==cc
        wr.writerow((split,s,c,name,w,k,hashlib.sha256(raw).hexdigest()))
print(f"{len(used)} TRAIN/DEV/HOLDOUT/SMOKE inputs disjoint, outside {len(old)} prior and official 3000")
