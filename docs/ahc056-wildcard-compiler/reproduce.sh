#!/usr/bin/env bash
set -euo pipefail
# bash reproduce.sh /absolute/official/gen /absolute/official/vis ./fresh-run 7 [/path/to/official-data]
here="$(cd "$(dirname "$0")" && pwd)"
gen="$(realpath "${1:?gen executable}")"
vis="$(realpath "${2:?vis executable}")"
mkdir -p "${3:?output directory}"
out="$(realpath "$3")"
cpu="${4:-}"
official="${5:-}"
[[ -z "$official" ]] || official="$(realpath "$official")"
pin=()
[[ -z "$cpu" ]] || pin=(taskset -c "$cpu")
cd "$here"
g++ -std=gnu++23 incumbent.cpp -o "$out/incumbent"
g++ -std=gnu++23 candidate.cpp -o "$out/frozen"
g++ -std=gnu++23 -DWILD_ROUTE_CONTROL=1 candidate.cpp -o "$out/control"
g++ -std=gnu++23 -DAHC056_TRACE=1 -DWILD_FIXED=1 candidate.cpp -o "$out/fixed"
g++ -std=gnu++23 -DWILD_FAST=0 unit_wildcard.cpp -o "$out/unit_scan"
g++ -std=gnu++23 unit_wildcard.cpp -o "$out/unit_sparse"
"${pin[@]}" "$out/unit_scan"
"${pin[@]}" "$out/unit_sparse"
for cohort in held extra; do
  t="$out/$cohort"; mkdir -p "$t/in"
  "$gen" "$cohort-seeds.txt" -v -d "$t/in" > "$t/meta.csv"
  "${pin[@]}" python3 compare.py "$vis" "$t/in" "$t/meta.csv" "$t/results.csv" "incumbent=$out/incumbent" "control=$out/control" "fixed=$out/fixed" "frozen=$out/frozen"
done
if [[ -n "$official" ]]; then
  t="$out/system"; mkdir -p "$t/in"
  "$gen" "$official/official-seeds.txt" -v -d "$t/in" > "$t/meta.csv"
  cmp "$t/meta.csv" "$official/official-inputs.csv"
  "${pin[@]}" python3 compare.py "$vis" "$t/in" "$t/meta.csv" "$t/inc-0.csv" "incumbent=$out/incumbent"
  "${pin[@]}" python3 compare.py "$vis" "$t/in" "$t/meta.csv" "$t/fin-0.csv" "control=$out/control" "frozen=$out/frozen"
  python3 audit_rank.py "$official" "$t/in" "$t" "$out/audit"
fi
