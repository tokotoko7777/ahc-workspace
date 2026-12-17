#!/usr/bin/env bash
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
test "$#" = 1
out=$(realpath -- "$1")
test -d "$out" && [ -z "$(find "$out" -mindepth 1 -print -quit)" ]
cd "$here"
sha256sum -c FREEZE.SHA256
export PYTHONDONTWRITEBYTECODE=1 LC_ALL=C
python3 src/generate.py "$out/frozen"
(cd "$out/frozen"; sha256sum -b CASES.json INVENTORY.json synthetic.in > SHA256SUMS; sha256sum -c SHA256SUMS)
g++ -std=gnu++23 src/sites.cpp -o "$out/sites"
"$out/sites" <"$out/frozen/synthetic.in" >"$out/PROGRAMS.jsonl"
python3 src/audit.py "$out/frozen/CASES.json" "$out/PROGRAMS.jsonl" TINY-REGRESSION.json "$out/audit"
