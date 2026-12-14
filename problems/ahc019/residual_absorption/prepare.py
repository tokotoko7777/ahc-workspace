"""Create fixed unseen official-generated AHC019 cohorts."""
import csv
import hashlib
from pathlib import Path
import subprocess
import sys

gen,system,dist,root,*prior=(Path(s).resolve() for s in sys.argv[1:])
PRIOR_SHA="08db725cbdc37734a2e8fbe5bc0cbc1e95d7a68933b7f43dcdd0ffc3d2a95e34"
sb=system.read_bytes()
assert hashlib.sha256(sb).hexdigest()==PRIOR_SHA
reference=set(map(int,sb.split()))
assert len(reference)==2000
local_distribution=set(map(int,dist.read_text().split()))
assert len(local_distribution)==100 and 0 in local_distribution
old={int(line.split()[1]) for p in prior for line in p.read_text().splitlines() if line.strip()}
assert len(old)==70
used=set()
hashes=set()
root.mkdir(parents=True,exist_ok=True)
with (root/"cases.csv").open("w",newline="") as f:
    wr=csv.writer(f,lineterminator="\n")
    wr.writerow(("split","d","seed","filename","sha256"))
    dims=range(5,15)
    for split,times,ds in (("dev",1,dims),("holdout",3,dims),("smoke",1,(5,7,9,11,13,14))):
        for d in ds:
            seeds=[int.from_bytes(hashlib.sha256(f"ahc019/guarded-absorb-v1/{split}/{d}/{i}".encode()).digest()[:8],"little")
                   for i in range(times)]
            assert len(set(seeds))==len(seeds) and not set(seeds)&(reference|local_distribution|old|used)
            used.update(seeds)
            group=root/f"{split}-{d:02}"
            group.mkdir(exist_ok=True)
            seedfile=group/"seeds.txt"
            seedfile.write_text("".join(f"{s}\n" for s in seeds))
            subprocess.run([gen,"--D",str(d),"--dir",str(group),seedfile],check=True)
            for i,s in enumerate(seeds):
                p=group/f"{i:04}.txt"
                raw=p.read_bytes()
                assert int(raw.splitlines()[0])==d
                sha=hashlib.sha256(raw).hexdigest()
                assert sha not in hashes
                hashes.add(sha)
                wr.writerow((split,d,s,str(p.relative_to(root)),sha))
print(len(used),"new cases outside prior 70, distributed 100 and system 2,000",flush=True)
