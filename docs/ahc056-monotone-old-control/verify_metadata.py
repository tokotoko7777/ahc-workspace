#!/usr/bin/env python3
"""Checks only saved identifier metadata. No generator or solver dependency."""
import csv
import hashlib
import json
import re
from collections import Counter
from pathlib import Path

root = Path(__file__).resolve().parent
meta = json.loads((root / "SOURCE_PROOFS.json").read_text())
expected = {
    "formal": (2000, 2000), "historical": (1470, 604), "frozen24": (24, 24)
}
sid = re.compile(r"0|[1-9][0-9]*")
digest = re.compile(r"[0-9a-f]{64}")
h = lambda data: hashlib.sha256(data).hexdigest()
fn = root / "EXCLUSION_IDS.csv"
assert h(fn.read_bytes()) == meta["cross_checks"]["all_verified_rows_sha256"]
rows = csv.DictReader(fn.open(newline=""))
assert rows.fieldnames == ["seed", "input_sha256", "scope"]
cnt, present = Counter(), Counter()
raws, previous = set(), -1
for row in rows:
    s, sha, scope = (row[k] for k in rows.fieldnames)
    assert sid.fullmatch(s) and previous < int(s) < (1 << 64)
    previous = int(s)
    assert scope in expected
    cnt[scope] += 1
    if sha:
        assert digest.fullmatch(sha) and sha not in raws
        raws.add(sha)
        present[scope] += 1
assert {name: (cnt[name], present[name]) for name in cnt} == expected
assert len(raws) == meta["unique_raw_input_hashes"] == 2628
assert sum(cnt.values()) - len(raws) == meta["known_id_without_raw_input_sha"] == 866
assert h(("\n".join(sorted(raws)) + "\n").encode()) == meta["cross_checks"]["raw_hash_set_sorted_sha256"]
assert meta["state"] == "BLOCKED_NO_ISSUE"
assert meta["documented_expected_total"] - sum(cnt.values()) == meta["missing_individual_identities"] == 20
with (root / "CATALOG_CONTENT_STATUS.csv").open(newline="") as f:
    records = tuple(csv.DictReader(f))
    catalog = {r["signature_sha256"] for r in records}
    assert len(catalog) == len(records) == 52
    assert all(digest.fullmatch(s) for s in catalog)
    assert sum(int(r["recorded_aliases"]) for r in records) == 146
    assert sum(r["recovery_status"] != "source_bytes_not_independently_recovered" for r in records) == 43
assert len(meta["source_proofs"]["formal_audit"]) == 20
assert sum(r["rows"] for r in meta["source_proofs"]["formal_audit"]) == 2000
assert len(meta["source_proofs"]["old_git_metadata"]) == 64
print("verified: 3494/3514 IDs, 2628 raw SHA, 866 missing raw SHA; 20 unknown IDs; BLOCKED_NO_ISSUE")
