#!/usr/bin/env bash
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
test "$#" = 1
out=$(realpath -- "$1")
test -d "$out" && [ -z "$(find "$out" -mindepth 1 -print -quit)" ]
cd "$here"
sha256sum -c FREEZE.SHA256
export PYTHONDONTWRITEBYTECODE=1 LC_ALL=C
python3 src/fixtures.py "$out/fixtures"
g++ -std=gnu++23 src/stitch.cpp -o "$out/stitch"
"$out/stitch" <"$out/fixtures/traces.in" >"$out/all-replays.jsonl"
python3 src/audit.py "$out/fixtures/traces.json" "$out/all-replays.jsonl" "$out/audit"
