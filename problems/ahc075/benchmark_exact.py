"""Measure the exact-only extension (exit 3 means no exact solution in the family)."""
import argparse
import csv
import random
import subprocess
import sys
import time
from pathlib import Path

p=argparse.ArgumentParser(description=__doc__)
p.add_argument("exact",type=Path)
p.add_argument("counter",type=Path)
p.add_argument("official_inputs",type=Path)
a=p.parse_args()
rng=random.Random(75404)
sets={
    "distrib": [(f.stem,f.read_bytes()) for f in sorted(a.official_inputs.glob("*.txt"))],
    "fresh": [(str(i),f"60 {rng.randrange(1,1<<60)}\n".encode()) for i in range(150)],
    "constructed": [(str(i),f"60 {s}\n".encode()) for i,s in enumerate(
        [1,2,3,63,1048575,1<<59,(1<<59)-1,(1<<59)+1,(1<<60)-2])],
}
out=csv.writer(sys.stdout)
out.writerow(["set","case","exact","k","seconds"])
for label,items in sets.items():
    for name,data in items:
        start=time.monotonic()
        got=subprocess.run([a.exact.resolve()],input=data,stdout=subprocess.PIPE,timeout=2)
        elapsed=time.monotonic()-start
        if got.returncode==3:
            assert not got.stdout
            out.writerow([label,name,0,"",round(elapsed,6)])
            continue
        got.check_returncode()
        count=subprocess.check_output([a.counter.resolve()],input=got.stdout,timeout=5)
        assert int(count)==int(data.split()[1]),(label,name)
        out.writerow([label,name,1,int(got.stdout.split()[0]),round(elapsed,6)])
