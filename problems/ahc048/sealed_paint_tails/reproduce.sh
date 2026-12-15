#!/usr/bin/env bash
set -euo pipefail
[[ $# == 2 ]]
root="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$1"
cd "$1"
work="$PWD"
cpu="$2"
if [[ ! -f official.zip ]]; then
  curl -fsSL --retry 2 https://img.atcoder.jp/ahc048/lI5DXOAV.zip -o official.zip
fi
printf '%s  %s\n' 109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb official.zip | sha256sum -c -
if [[ ! -f tools/Cargo.toml ]]; then unzip -q official.zip; fi
(cd tools && cargo build --locked --release --bin gen --bin vis)
gen="$work/tools/target/release/gen"
vis="$work/tools/target/release/vis"
cxx="${CXX:-g++}"
"$cxx" -std=c++23 "$root/incumbent.cpp" -o saved
for spec in static3:1 int3:2 split3:3 timed_static:4 timed_split:5; do
  "$cxx" -std=c++23 -DAHC048_ARM="${spec#*:}" -DAHC048_DIAGNOSTIC "$root/greedy_split_study.cpp" -o "${spec%:*}"
done
"$cxx" -std=c++23 -DAHC048_DIAGNOSTIC "$root/final_solver.cpp" -o timed_sealed
"$cxx" -std=c++23 "$root/final_solver.cpp" -o bare_sealed
sed 's/^#define AHC048_ARM 6$/#define AHC048_ARM 4/' "$root/final_solver.cpp" > bare_static.cpp
"$cxx" -std=c++23 bare_static.cpp -o bare_static
"$cxx" -std=c++23 "$root/unit_reserve.cpp" -o unit
"$cxx" -std=c++23 "$root/unit_sealed.cpp" -o unit_sealed
"$cxx" -std=c++23 "$root/perf_recipes.cpp" -o perf
for set in dev holdout bare; do
  "$gen" "$root/$set-seeds.txt" -d "$set-in" -v > "$set-input.csv"
done
head -3 "$root/stress-seeds.txt" > stress-d10.txt
tail -3 "$root/stress-seeds.txt" > stress-d10000.txt
"$gen" stress-d10.txt -d stress-low-in -v --K 20 --T 4000 --D 10 > stress-low-input.csv
"$gen" stress-d10000.txt -d stress-high-in -v --K 4 --T 4000 --D 10000 > stress-high-input.csv
taskset -c "$cpu" ./unit | tee unit.txt
taskset -c "$cpu" ./unit_sealed | tee unit-sealed.txt
taskset -c "$cpu" ./perf dev-in/*.txt | tee fixed-work.txt
run() {
  local phase="$1" cases="$2"
  shift 2
  taskset -c "$cpu" python3 "$root/benchmark.py" "$vis" "$cases-in" "$cases-input.csv" "$phase" "$@"
}
run fixed-dev dev saved=saved static3=static3 int3=int3 split3=split3
run time-dev dev timed_static=timed_static timed_split=timed_split
run sealed-dev dev timed_static=timed_static timed_sealed=timed_sealed
run holdout holdout saved=saved static3=static3 int3=int3 split3=split3 timed_static=timed_static timed_split=timed_split timed_sealed=timed_sealed
for data in bare stress-low stress-high; do
  run "$data" "$data" saved=saved timed_static=bare_static timed_sealed=bare_sealed
done
python3 "$root/compare.py" {fixed-dev,time-dev,sealed-dev,holdout,bare,stress-low,stress-high}/results.csv
