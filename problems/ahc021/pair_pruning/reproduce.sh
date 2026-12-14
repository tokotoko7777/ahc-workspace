#!/usr/bin/env bash
# Usage: bash reproduce.sh <ahc-workspace checkout> <official tools dir> <new work dir>
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo="$(realpath "$1")"
tools="$(realpath "$2")"
mkdir -p "$3"
work="$(realpath "$3")"
ref=ce5987e9b2769010a4568b3442108f2e02e29909
rust="$tools/target/release"
mkdir -p "$work/archive"
git -C "$repo" archive "$ref" LICENSE scripts/bundle.py library/tree-beam-search.hpp library/radix-heap.hpp \
  library/swap-suffix-pruning.hpp problems/ahc021/main.cpp problems/ahc021/dev-seeds.txt \
  problems/ahc021/holdout-seeds.txt problems/ahc021/prune-dev-seeds.txt problems/ahc021/prune-holdout-seeds.txt \
  | tar -x -C "$work/archive"
(cd "$work/archive" && python3 scripts/bundle.py problems/ahc021/main.cpp -o "$work/archive.cpp")
python3 "$here/fast_routes.py" "$work/archive.cpp" "$here/fast_queue.inc" "$work/fast.cpp"
python3 "$here/assemble.py" "$work/fast.cpp" "$here/pair_pruning.inc" "$here/runner.inc" "$work/pair.cpp"
cmp "$work/pair.cpp" "$here/pair.cpp"
cp "$here/pair_test.cpp" "$work/"
g++ -std=c++23 "$work/pair.cpp" -o "$work/bare"
g++ -std=c++23 "$work/pair_test.cpp" -o "$work/pair_test"
for arm in 0 1 2 3; do
  { printf '#define AHC021_ARM %s\n#define AHC021_STATS\n' "$arm"; cat "$work/pair.cpp"; } > "$work/arm-$arm.cpp"
  g++ -std=c++23 "$work/arm-$arm.cpp" -o "$work/arm-$arm"
done
run=( )
if [[ -n "${AHC021_CPU:-}" ]]; then run=(taskset -c "$AHC021_CPU"); fi
"${run[@]}" "$work/pair_test"
"${run[@]}" python3 "$here/prepare.py" "$rust/gen" "$tools/seeds.txt" "$work/cases" \
  "$work/archive/problems/ahc021/"*seeds.txt
"${run[@]}" python3 "$here/bench.py" run "$work/cases" "$work/outputs" "$rust/vis" \
  "$work/arm-0" "$work/arm-1" "$work/arm-2" "$work/arm-3" "$work/bare" "$work/results.csv"
