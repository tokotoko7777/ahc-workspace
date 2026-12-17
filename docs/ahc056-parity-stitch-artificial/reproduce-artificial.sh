#!/usr/bin/env bash
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
test "$#" = 1
out=$(realpath -- "$1")
test -d "$out" && [ -z "$(find "$out" -mindepth 1 -print -quit)" ]
cd "$here"
sha256sum -c FREEZE.SHA256
export PYTHONDONTWRITEBYTECODE=1 LC_ALL=C
# Reuse the first run's already-frozen input; do not regenerate or choose cases.
(cd saved-inputs; sha256sum -c SHA256SUMS)
g++ -std=gnu++23 src/stitch.cpp -o "$out/stitch"
"$out/stitch" < saved-inputs/traces.in >"$out/all-replays.jsonl"
python3 src/audit.py saved-inputs/traces.json "$out/all-replays.jsonl" "$out/audit"
gzip -cd failed/previous-output.jsonl.gz >"$out/previous-output.jsonl"
python3 src/q1_regression.py saved-inputs/traces.json "$out/previous-output.jsonl" "$out/all-replays.jsonl" "$out/REGRESSION.json"
