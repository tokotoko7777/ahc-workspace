"""Verify already archived synthetic outputs; no solver or compile here."""
import hashlib
import json
import re
from pathlib import Path

d=Path("raw-v1")
same=(d/"test23.stdout").read_bytes()
assert same==(d/"test17.stdout").read_bytes()
line=re.fullmatch(rb"queries=(\d+) random_pairs=(\d+) checked64_range_rejections=(\d+) cancelled_builds=(\d+) cancelled_queries=(\d+) allocation_failures=(\d+)\n",same)
assert line
assert tuple(map(int,line.groups()))==(50029,5160,8,15,7,7)
ex=(d/"example23.stdout").read_bytes()
assert ex==(d/"example17.stdout").read_bytes()==(d/"bundled.stdout").read_bytes()==b"preferred payload\n"
assert b"// Source project: https://github.com/tokotoko7777/ahc-workspace" in (d/"bundled-example.cpp").read_bytes()
for p in d.glob("*.stderr"):
    assert not p.read_bytes(),str(p)
locks={k:v for k,v in (l.split("\t") for l in (d/"lock.log").read_text().splitlines())}
assert set(locks)=={"acquired","released"}
print(json.dumps(dict(stage="artificial-only no solver integration",
    compiled_modes=["gnu++23","gnu++17"], committed_results={
        "brute_queries_each":50029,"random_pairs_each":5160,
        "checked64_range_rejections_each":8,
        "cancelled_builds_each":15,"cancelled_queries_each":7,
        "allocation_failures_each":7,
    }, example=ex.decode().strip(), bundled_status="same result and source comment",
    candidate_sha={str(p):hashlib.sha256(p.read_bytes()).hexdigest() for p in [
        Path("library/morton-nearest-3d.hpp"),Path("tests/morton-nearest-3d-test.cpp"),
        Path("examples/morton-nearest-3d-usage.cpp"),d/"test23.stdout",d/"test17.stdout",d/"bundled-example.cpp"]},
    lock_occupancy_not_speed=locks, performance_measured=False, old_solver_changed=False,
    official_cases_run=0),ensure_ascii=False,indent=2))

