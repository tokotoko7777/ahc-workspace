"""Compare two solvers under the same inputs, using independent subset-count DP."""
import csv
import argparse
import random
import subprocess
import sys
import time
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("baseline", type=Path)
p.add_argument("solver", type=Path)
p.add_argument("counter", type=Path)
p.add_argument("official_input_dir", type=Path)
p.add_argument("--holdout-seed", type=int, default=750212)
a = p.parse_args()

def run(argv, data):
    return subprocess.run([argv.resolve()], input=data, capture_output=True, check=True, timeout=5).stdout

def score(s, count, k):
    # ceil(scale*log2(v)) == ceil(log2(v**scale)), all with exact integers.
    d = abs(s - count)
    return (260000 - (k**10000 - 1).bit_length() if not d
            else 60000 - ((d + 1)**1000 - 1).bit_length())

rng = random.Random(a.holdout_seed)
sets = {
    "distributed": [(f.stem, f.read_bytes()) for f in sorted(a.official_input_dir.glob("*.txt"))],
    "python-holdout": [(str(i), f"60 {rng.randrange(1,1<<60)}\n".encode()) for i in range(150)],
    "edge": [(str(i), f"60 {s}\n".encode()) for i,s in enumerate(
        [1,2,3,7,63,1048575,1048576,1048577,(1<<59)-1,1<<59,(1<<59)+1,(1<<60)-2,(1<<60)-1])],
}
if len(sets["distributed"]) != 100:
    raise SystemExit("expected the distributed 100 cases")
out = csv.writer(sys.stdout)
out.writerow(["set","case","baseline","candidate","base_error","candidate_error","base_k","candidate_k","base_s","candidate_s"])
for name, rows in sets.items():
    for case, data in rows:
        s = int(data.split()[1])
        got = []
        for solver in [a.baseline, a.solver]:
            start = time.monotonic()
            answer = run(solver,data)
            elapsed = time.monotonic() - start
            count = int(run(a.counter,answer))
            k = int(answer.split()[0])
            got.append((score(s,count,k),abs(s-count),k,round(elapsed,6)))
        out.writerow([name,case,*(got[j][i] for i in range(4) for j in range(2))])
