#!/usr/bin/env bash
# Usage: bash reproduce.sh <ahc-workspace checkout with reference> <official tools dir> <new work dir>
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo="$(realpath "$1")"
tools="$(realpath "$2")"
mkdir -p "$3"
work="$(realpath "$3")"
ref=411425e2f761d00f879c4965b8eee3b9e959e56a
rust="$tools/target/release"
mkdir -p "$work/archive"
git -C "$repo" archive "$ref" LICENSE scripts/bundle.py library/dsu.hpp library/rooted-terminal-tree.hpp \
  problems/ahc020/main.cpp problems/ahc020/benchmark-results.csv problems/ahc020/joint-results.csv \
  | tar -x -C "$work/archive"
(cd "$work/archive" && python3 scripts/bundle.py problems/ahc020/main.cpp -o "$work/archive.cpp")
python3 "$here/assemble.py" "$work/archive.cpp" "$here/fast_wire.inc" "$here/twigs.inc" "$work/twig.cpp"
cmp "$work/twig.cpp" "$here/twig.cpp"
cp "$here/twig_test.cpp" "$here/wire_test.cpp" "$work/"
g++ -std=c++23 "$work/twig.cpp" -o "$work/bare"
g++ -std=c++23 "$work/twig_test.cpp" -o "$work/twig_test"
g++ -std=c++23 "$work/wire_test.cpp" -o "$work/wire_test"
for arm in 0 1 2; do
  { printf '#define AHC020_ARM %s\n#define AHC020_STATS\n' "$arm"; cat "$work/twig.cpp"; } > "$work/arm-$arm.cpp"
  g++ -std=c++23 "$work/arm-$arm.cpp" -o "$work/arm-$arm"
done
run=( )
if [[ -n "${AHC020_CPU:-}" ]]; then run=(taskset -c "$AHC020_CPU"); fi
"${run[@]}" "$work/twig_test"
"${run[@]}" python3 "$here/prepare.py" "$rust/gen" "$tools/seeds.txt" "$work/cases" \
  "$work/archive/problems/ahc020/benchmark-results.csv" "$work/archive/problems/ahc020/joint-results.csv"
for i in 0000 0001 0002 0003 0004 0005; do
  "${run[@]}" "$work/wire_test" < "$work/cases/in/$i.txt"
done
"${run[@]}" python3 "$here/bench.py" run "$work/cases" "$work/outputs" "$rust/vis" \
  "$work/arm-0" "$work/arm-1" "$work/arm-2" "$work/bare" "$work/results.csv"
