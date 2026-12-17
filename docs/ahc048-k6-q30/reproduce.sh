#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
test $# = 1
out="$(realpath -m "$1")"
test ! -e "$out"
mkdir -p "$out"
cd "$here"
export PYTHONDONTWRITEBYTECODE=1
python3 src/bundle.py "$out/k6_probe_single.cpp"
cmp "$out/k6_probe_single.cpp" evidence/k6_probe_single.cpp
g++ -std=c++23 "$out/k6_probe_single.cpp" -o "$out/k6_probe"
"$out/k6_probe" toy >"$out/toy.tsv"
"$out/k6_probe" geometry >"$out/geometry.tsv"
"$out/k6_probe" generated evidence/inputs/*.txt >"$out/generated.tsv"
# Branchwork counts with this GNU nth_element implementation are in the reference.
# A different build can change tree layout while the exact match asserts still pass.
for t in toy geometry generated; do cmp "evidence/$t.tsv" "$out/$t.tsv"; done
