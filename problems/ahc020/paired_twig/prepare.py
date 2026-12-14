"""Disjoint official-generated development, holdout, smoke cases."""
import csv
import hashlib
import subprocess
import sys
from pathlib import Path

gen,distribution,out,*history=(Path(x).resolve() for x in sys.argv[1:])
distributed=set(map(int,distribution.read_text().split()))
assert distributed==set(range(100))
old=set()
for path in history:
    with path.open() as f:
        old.update(int(r["seed"]) for r in csv.DictReader(f))
assert len(old)==64
cases=[]
for split,n in (("dev",10),("holdout",24),("smoke",6)):
    for i in range(n):
        seed=int.from_bytes(hashlib.sha256(f"ahc020/dual-terminal-twig-v1/{split}/{i}".encode()).digest()[:8],"little")
        cases.append((split,seed))
ss={seed for _,seed in cases}
assert len(ss)==len(cases) and not ss&(old|distributed)
out.mkdir(parents=True,exist_ok=True)
seedfile=out/"seeds.txt"
seedfile.write_text("".join(f"{seed}\n" for _,seed in cases))
subprocess.run([gen,"--dir",out/"in",seedfile],check=True)
with (out/"cases.csv").open("w",newline="") as f:
    w=csv.writer(f,lineterminator="\n")
    w.writerow(("split","seed","filename","n","m","k","sha256"))
    shas=set()
    for i,(s,seed) in enumerate(cases):
        name=f"in/{i:04}.txt"
        raw=(out/name).read_bytes()
        n,m,k=map(int,raw.splitlines()[0].split())
        assert n==100 and 100<=m<=300 and 2000<=k<=5000
        sha=hashlib.sha256(raw).hexdigest()
        assert sha not in shas
        shas.add(sha)
        w.writerow((s,seed,name,n,m,k,sha))
print(f"{len(cases)} distinct generated cases, outside archive {len(old)} and distributed {len(distributed)} seeds")
