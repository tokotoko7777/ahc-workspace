#!/usr/bin/env bash
# Usage: bash reproduce.sh <ahc-workspace checkout with pinned commit> <official tools dir> <system-seeds.txt> <new work dir>
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo="$(realpath "$1")"
tools="$(realpath "$2")"
system="$(realpath "$3")"
mkdir -p "$4"
work="$(realpath "$4")"
ref=0cca8b704bae33b8ad70a32d5db6ae139fb5c054
rust="$tools/target/release"

mkdir -p "$work/archive"
git -C "$repo" archive "$ref" LICENSE scripts/bundle.py library/implicit-multi-source-dijkstra.hpp \
  problems/ahc018/main.cpp problems/ahc018/benchmark-results.csv problems/ahc018/route-results.csv \
  | tar -x -C "$work/archive"
(cd "$work/archive" && python3 scripts/bundle.py problems/ahc018/main.cpp -o "$work/archive.cpp")
for mode in 0 1 2; do
  { printf '#pragma GCC optimize("O3")\n#define AHC018_ROUTE_PROBES %s\n' "$mode"; cat "$work/archive.cpp"; } > "$work/archive-$mode.cpp"
  g++ -std=c++23 "$work/archive-$mode.cpp" -o "$work/archive-$mode"
done

# Perform all comparisons serially on one logical CPU if taskset is available.
run=( )
if [[ -n "${AHC018_CPU:-}" ]]; then run=(taskset -c "$AHC018_CPU"); fi
"${run[@]}" python3 "$here/prepare.py" "$rust/gen" "$system" "$work/cases" \
  "$work/archive/problems/ahc018/benchmark-results.csv" "$work/archive/problems/ahc018/route-results.csv"
"${run[@]}" python3 "$here/fit.py" "$rust/tester" "$work/archive-1" "$work/cases" "$work/training.csv" "$work/quantiles.inc"
cmp "$work/quantiles.inc" "$here/quantiles.inc"
python3 "$here/assemble.py" "$work/archive.cpp" "$here/policy.inc" "$work/quantiles.inc" "$work/conditional_power.cpp"
cmp "$work/conditional_power.cpp" "$here/conditional_power.cpp"

cp "$here/power_policy_test.cpp" "$work/"
g++ -std=c++23 "$work/conditional_power.cpp" -o "$work/conditional"
g++ -std=c++23 -DAHC018_POWER_OFFLINE "$work/conditional_power.cpp" -o "$work/offline"
g++ -std=c++23 -DAHC018_POWER_DIAGNOSTIC "$work/conditional_power.cpp" -o "$work/diagnostic"
g++ -std=c++23 "$work/power_policy_test.cpp" -o "$work/policy_test"
"${run[@]}" "$work/policy_test"
"${run[@]}" python3 "$here/compare.py" run "$rust/tester" "$work/cases" \
  "$work/archive-0" "$work/archive-2" "$work/archive-1" "$work/conditional" "$work/offline" \
  "$work/official-comparison.csv" "$work/fixed-path.csv"
python3 "$here/compare.py" analyze "$work/official-comparison.csv" "$work/fixed-path.csv"
"${run[@]}" python3 "$here/smoke.py" "$rust/tester" "$work/cases" "$work/conditional" "$work/diagnostic" "$work/smoke.csv"
