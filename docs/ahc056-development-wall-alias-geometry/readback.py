#!/usr/bin/env python3
"""Readonly re-aggregation from frozen roster and diagnostic CSV; no archive/solver access."""
import csv
import hashlib
import json
from pathlib import Path

root = Path(__file__).resolve().parent
out = root / "result"
def csvrows(path):
    with path.open(newline="") as f:
        return list(csv.DictReader(f))
def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()
rr = csvrows(root / "ROSTER.csv")
actual = csvrows(out / "per_case.csv")
summary = json.loads((out / "summary.json").read_text())
artifacts = json.loads((out / "archive_proof.json").read_text())
opened = json.loads((out / "OPEN.json").read_text())
locks = json.loads((out / "LOCK_EVENTS.json").read_text())
assert opened["acquired_utc"] == locks["acquired_utc"] and locks["released_utc"] >= locks["acquired_utc"]
assert opened["shared_lock_id"] == locks["shared_lock_id"] == [65040, 1222241]
assert opened["cpu"] == locks["cpu"] == 8
assert sha(root / "ROSTER.csv") == "f0b2b178292408bb03426b4b0edb6ac1895b31f713a4cbca44a3905aac248a1d"
groups = {"stationary-probe/probe": 12, "slack-route/probe": 8}
assert len(actual) == len(rr) == 20
for old, result in zip(rr, actual):
    assert all(old[k] == result[k] for k in ("cohort", "seed", "file", "T"))
    assert old["input_sha256"] == result["expected_input_sha256"]
    assert old["stdout_sha256"] == result["expected_stdout_sha256"]
    assert old["old_motion_sha256"] == result["expected_move_sha256"]
    assert old["X"] == result["expected_X"]
    assert old["base_steps"] == result["expected_steps"]
    assert old["free_T_minus_base"] == result["expected_free_T"]
    assert int(result["expected_visits"]) == int(old["X"])-1
    if result["status"] == "UNKNOWN":
        assert result["reason"] and all(not result[k] for k in ("pairs", "eligible_visits", "old_visits"))
        continue
    assert result["status"] == "VERIFIED" and not result["reason"]
    for k in ("input_sha256", "stdout_sha256", "move_sha256", "X", "steps", "free_T"):
        assert result[f"expected_{k}"] == result[f"observed_{k}"]
    dval = lambda col: int(result[col])
    assert dval("old_visits") == dval("expected_visits")
    assert dval("old_wall_stops") == dval("old_S_stops") == 0
    assert 0 <= dval("eligible_unique_cells") <= min(dval("old_unique_cells"), dval("eligible_visits"))
    assert 0 <= dval("eligible_visits") <= dval("old_visits")
    assert dval("eligible_visits") == sum(dval(k) for k in ("interior_only_visits", "border_only_visits", "both_kind_visits"))
    for i in ("inner", "border"):
        sum_pairs = sum(dval(f"I_{i}_{d}") * dval(f"J_{d}") for d in "UDLR")
        assert sum_pairs == dval(("interior" if i == "inner" else i) + "_pairs")
    assert dval("pairs") == dval("interior_pairs") + dval("border_pairs")
for tag, reported in [("all", summary["cases"]), *summary["groups"].items()]:
    rows = [r for r in actual if tag == "all" or r["cohort"] == tag]
    known = [r for r in rows if r["status"] == "VERIFIED"]
    unknown = [r for r in rows if r["status"] == "UNKNOWN"]
    assert len(rows) == reported["roster"] == (20 if tag == "all" else groups[tag])
    assert len(known) == reported["verified"] and len(unknown) == reported["unknown"]
    assert sum(int(r["expected_visits"]) for r in rows) == reported["known_visit_denominator_from_signed_roster"]
    assert sum(int(r["expected_visits"]) for r in unknown) == reported["unknown_visit_denominator"]
    for k, v in reported["totals_on_verified_only"].items():
        assert sum(int(r[k]) for r in known) == v, k
    for part, col in (("", "eligible_visits"), ("_interior", "interior_pairs"), ("_border", "border_pairs")):
        assert sum(int(r[col]) > 0 for r in known) == reported[f"known_cases_with{part}_candidate"]
for name, artifact in artifacts.items():
    if artifact["status"] == "SIGNED_ARCHIVE_MATCH":
        assert artifact["expected_bytes"] == artifact["observed_bytes"]
        assert artifact["expected_sha256"] == artifact["observed_sha256"]
    assert artifact["permitted_members"] == 2*groups[name]
    assert artifact["members_read"] + artifact["missing_or_unusable_members"] == 2*groups[name]
print("READBACK_OK", summary["cases"]["verified"], "verified of 20; no solver, no score, no generation")
