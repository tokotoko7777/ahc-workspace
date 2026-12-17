#!/usr/bin/env python3
"""Restore a stored metadata-only exclusion union; never generate inputs."""
import csv
import hashlib
import json
from pathlib import Path
import re
import sys

here = Path(__file__).resolve().parent
data = json.loads((here/"COVERAGE.json").read_text(encoding="utf-8"))
if len(sys.argv) != 2:
    sys.exit("usage: reconstruct_exclusions.py archived-excluded.txt")
old = Path(sys.argv[1]).read_bytes()


def check(actual, expected):
    if actual != expected:
        raise SystemExit((actual, expected))


def sha(b):
    return hashlib.sha256(b).hexdigest()


def token(s):
    if not re.fullmatch(r"0|[1-9][0-9]*", s, flags=re.ASCII):
        raise SystemExit("noncanonical seed")
    x = int(s)
    if x > (1 << 64)-1:
        raise SystemExit("seed outside u64")
    return x


def canonical(a):
    return ("\n".join(map(str, sorted(a)))+"\n").encode("ascii")


check(sha(old), data["base"]["sha256"])
source = [token(x) for x in old.decode("ascii").splitlines()]
check(len(source), data["base"]["size"])
check(len(set(source)), len(source))
with (here/"ADDED_SEEDS.tsv").open(newline="",encoding="utf-8") as f:
    new = list(csv.DictReader(f,delimiter="\t"))
extra = {token(row["seed"]) for row in new}
check(len(extra), len(new))
check(len(extra), data["addition_count"])
check(set(source)&extra, set())
restore = set(source)|extra
check(len(restore), data["current_count"])
check(sha(canonical(restore)), data["new_registry_sha"])
with (here/"KNOWN_CASE_SHA256.tsv").open(newline="",encoding="utf-8") as f:
    rows=list(csv.DictReader(f,delimiter="\t"))
pairs={token(row["seed"]):row["input_sha256"] for row in rows}
check(len(pairs), len(rows))
check(len(pairs), data["seeds_bound_to_raw_sha"])
check(set(pairs)-restore, set())
for v in pairs.values():
    if not re.fullmatch(r"[0-9a-f]{64}",v,flags=re.ASCII):
        raise SystemExit("noncanonical sha")
hashes=sorted(set(pairs.values()))
check(len(hashes),data["raw_sha_count"])
check(sha(("\n".join(hashes)+"\n").encode("ascii")),data["input_sha_registry_sha"])
for a in new:
    check(pairs.get(token(a["seed"]),"-"),a["input_sha256"])
sys.stdout.buffer.write(canonical(restore))
