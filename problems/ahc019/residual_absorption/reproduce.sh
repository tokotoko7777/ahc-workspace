#!/usr/bin/env bash
# Usage: bash reproduce.sh <ahc-workspace checkout> <official tools dir> <system-seeds.txt> <new work dir>
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo="$(realpath "$1")"
tools="$(realpath "$2")"
system="$(realpath "$3")"
mkdir -p "$4"
work="$(realpath "$4")"
ref=79fa2df9de9de4de4d658ea3f374ff983d7e4753
rust="$tools/target/release"
mkdir -p "$work/archive"
git -C "$repo" archive "$ref" LICENSE scripts/bundle.py library/cube-rotations.hpp \
  problems/ahc019/main.cpp problems/ahc019/dev-seeds.txt problems/ahc019/holdout-seeds.txt \
  problems/ahc019/rebuild-dev-seeds.txt problems/ahc019/rebuild-holdout-seeds.txt | tar -x -C "$work/archive"
(cd "$work/archive" && python3 scripts/bundle.py problems/ahc019/main.cpp -o "$work/archive.cpp")
python3 "$here/assemble.py" "$work/archive.cpp" "$here/absorption.inc" "$work/absorb.cpp"
cmp "$work/absorb.cpp" "$here/absorb.cpp"
g++ -std=c++23 "$work/absorb.cpp" -o "$work/bare"
for arm in 0 1 2; do
  { printf '#define AHC019_ARM %s\n#define AHC019_STATS\n' "$arm"; cat "$work/absorb.cpp"; } > "$work/arm-$arm.cpp"
  g++ -std=c++23 "$work/arm-$arm.cpp" -o "$work/arm-$arm"
done
cp "$here/residual_test.cpp" "$work/"
g++ -std=c++23 "$work/residual_test.cpp" -o "$work/residual_test"
run=( )
if [[ -n "${AHC019_CPU:-}" ]]; then run=(taskset -c "$AHC019_CPU"); fi
"${run[@]}" "$work/residual_test"
"${run[@]}" python3 "$here/prepare.py" "$rust/gen" "$system" "$tools/seeds.txt" "$work/cases" \
  "$work/archive/problems/ahc019/"*seeds.txt
"${run[@]}" python3 "$here/bench.py" run "$work/cases" "$work/outputs" "$rust/vis" \
  "$work/arm-0" "$work/arm-1" "$work/arm-2" "$work/bare" "$work/results.csv"
