#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
test $# = 1
out="$(realpath -m "$1")"
test ! -e "$out"
mkdir -p "$out"/{frozen,measured}
cd "$root"
sha256sum -c --quiet SHA256SUMS
tar -xzf evidence/new-development-inputs.tar.gz -C "$out/frozen"
cp evidence/frozen/{selected.csv,generated.csv} "$out/frozen/"
tar -xzf evidence/raw-scoring-and-clocks.tar.gz -C "$out/measured"
PYTHONDONTWRITEBYTECODE=1 python3 tools/recover_summary.py "$out/frozen" "$out/measured" >"$out/summary-log.txt"
PYTHONDONTWRITEBYTECODE=1 python3 tools/readback.py "$out/frozen" "$out/measured"
for f in summary.json positive-compare.csv off-variance.csv; do cmp "evidence/$f" "$out/measured/$f";done
