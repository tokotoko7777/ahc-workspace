#!/usr/bin/env bash
# Usage: bash reproduce.sh /abs/official/tools /abs/output [quick|full]
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
tools=$(cd -- "${1:?Official Rust tools directory}" && pwd)
out=${2:?New local output directory}
run=${3:-quick}
case "$run" in quick|full) ;; *) echo "Use quick or full" >&2; exit 2;; esac
mkdir -p -- "$out"
out=$(cd -- "$out" && pwd)
gen="$tools/target/release/gen"
vis="$tools/target/release/vis"
if [[ ! -x "$gen" || ! -x "$vis" ]]; then
  (cd "$tools"; cargo build --release --locked --bin gen --bin vis)
fi
if [[ -n "${AHC058_CPU:-}" ]]; then
  pin=(taskset -c "$AHC058_CPU")
else
  pin=()
fi
cxx=${CXX:-g++}
g() { "$cxx" -std=c++23 "$@"; }
b() { "${pin[@]}" python3 "$here/bench.py" --gen "$gen" --vis "$vis" "$@"; }
python3 "$here/make_study.py" "$out/regenerated.cpp"
cmp "$out/regenerated.cpp" "$here/final_solver.cpp"
python3 "$here/make_study.py" "$out/polished.cpp" 7
g "$here/final_solver.cpp" -o "$out/fast_plain"
g "$out/polished.cpp" -o "$out/late_plain"
g "$here/prior.cpp" -o "$out/prior_plain"
g "$here/differential.cpp" -o "$out/differential"
"${pin[@]}" "$out/differential" > "$out/differential.txt"
if [[ "$run" == quick ]]; then
  b --out "$out/quick.csv" --split bare --count 2 --arm "prior=$out/prior_plain" --arm "fast=$out/fast_plain" --arm "late=$out/late_plain"
  python3 "$here/summarize.py" "$out/quick.csv"
  exit 0
fi
g -DAHC058_TIME_LIMIT_MS=1620 "$here/prior.cpp" -o "$out/exact_old"
g -DAHC058_SA_ITERATIONS=400 -DAHC058_TIME_LIMIT_MS=4500 "$here/prior.cpp" -o "$out/fixed_original"
for k in 0 1 2 3 4 5 7; do
  g -DAHC058_STUDY_MODE="$k" -DAHC058_STUDY_LOG "$here/final_solver.cpp" -o "$out/arm$k"
done
for k in 1 2 3 4; do
  g -DAHC058_STUDY_MODE="$k" -DAHC058_STUDY_LOG -DAHC058_V1_PREFIX=1 -DAHC058_COMMON_STEPS=1800 "$here/final_solver.cpp" -o "$out/v1-$k"
done
g -DAHC058_STUDY_MODE=6 -DAHC058_STUDY_LOG -DAHC058_V1_PREFIX=1 -DAHC058_COMMON_STEPS=400 "$here/final_solver.cpp" -o "$out/fixed_priced"
b --out "$out/fixed-work.csv" --split smoke --count 8 --arm "old=$out/fixed_original" --arm "priced=$out/fixed_priced"
b --out "$out/dev.csv" --split dev --count 8 --arm "exact_old=$out/exact_old" --arm "fast_old=$out/arm0" --arm "old_block=$out/v1-1" --arm "one=$out/v1-2" --arm "coupled=$out/v1-3" --arm "cross=$out/v1-4"
b --out "$out/dev-strengthened.csv" --split dev --count 8 --arm "fast_old=$out/arm0" --arm "old_block=$out/arm1" --arm "one=$out/arm2" --arm "coupled=$out/arm3" --arm "cross=$out/arm4" --arm "old_continued=$out/arm5"
b --out "$out/dev-polish.csv" --split dev --count 8 --arm "late_cross=$out/arm7"
b --out "$out/holdout.csv" --split holdout --count 20 --arm "exact_old=$out/exact_old" --arm "fast_old=$out/arm0" --arm "old_continued=$out/arm5" --arm "coupled=$out/arm3" --arm "cross=$out/arm4" --arm "late_cross=$out/arm7"
b --out "$out/bare.csv" --split bare --count 8 --arm "prior=$out/prior_plain" --arm "fast=$out/fast_plain" --arm "late=$out/late_plain"
b --out "$out/released.csv" --split released --official-tools "$tools" --count 50 --arm "prior=$out/prior_plain" --arm "fast=$out/fast_plain" --arm "late=$out/late_plain"
python3 "$here/summarize.py" "$out/"*.csv
