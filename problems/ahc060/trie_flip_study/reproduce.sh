#!/usr/bin/env bash
# bash reproduce.sh /path/to/unzipped/tools /path/to/new/output [quick|full]
set -euo pipefail
p=$(cd "$(dirname "$0")" && pwd)
tools=$(cd "${1:?official tools path}" && pwd)
out=${2:?new output directory}
mode=${3:-quick}
case "$mode" in quick|full) ;; *) exit 2;; esac
mkdir "$out"
out=$(cd "$out" && pwd)
if [[ ! -x "$tools/target/release/gen" || ! -x "$tools/target/release/vis" ]]; then
  (cd "$tools" && cargo build --release --locked --bin gen --bin vis)
fi
pin=()
if [[ -n "${AHC060_CPU:-}" ]]; then pin=(taskset -c "$AHC060_CPU"); fi
g(){ "${CXX:-g++}" -std=c++23 "$@"; }
b(){ local name="$1";shift; "${pin[@]}" python3 "$p/bench.py" "$tools" "$out" "$out/$name.csv" "$@"; }
python3 "$p/generate.py" "$out/solver.cpp"
cmp "$p/solver.cpp" "$out/solver.cpp"
g -O3 "$p/prior.cpp" -o "$out/old"
g "$p/solver.cpp" -o "$out/plain"
g -DSTUDY "$p/solver.cpp" -o "$out/search"
g "$p/differential.cpp" -o "$out/diff"
"${pin[@]}" "$out/diff" | tee "$out/differential.txt"
if [[ "$mode" == quick ]]; then
  b smoke bare 2 old plain diag_scan veto_2
  python3 "$p/summarize.py" "$out/smoke.csv"
  python3 "$p/summarize.py" --diag "$out/smoke.diag.csv" "$out/diagnosis-smoke.csv"
  exit 0
fi
b dev dev 12 old legacy_0 diag_scan veto_2 cautious_3 pool_4
b dev-equal dev 12 legacy_0 veto_2 rep_5 flip_6
b holdout holdout 24 old legacy_0 diag_scan veto_2 rep_5 flip_6
b alternate alternate 8 legacy_0.500901 veto_2.500901
b bare bare 8 old plain
b released released 50 old plain
python3 "$p/summarize.py" "$out"/{dev,dev-equal,holdout,alternate,bare,released}.csv | tee "$out/summary.txt"
for group in dev holdout;do
  python3 "$p/summarize.py" --diag "$out/$group.diag.csv" "$out/diagnosis-$group.csv"
done
