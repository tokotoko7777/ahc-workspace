#!/usr/bin/env bash
set -euo pipefail
[[ $# == 2 ]]
src="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$1"
cd "$1"
work="$PWD"
cpu="$2"
cxx="${CXX:-g++}"
if [[ ! -f official.zip ]]; then
    curl -fsSL --retry 2 https://img.atcoder.jp/ahc050/k1BmZE1o.zip -o official.zip
fi
printf '%s  %s\n' 86f8e49153c72e20637cc166419e3eae929324ffb515c3a0c8bd25e219a11692 official.zip | sha256sum -c -
if [[ ! -f tools/Cargo.toml ]]; then unzip -q official.zip; fi
(cd tools && RUST_FONTCONFIG_DLOPEN="${RUST_FONTCONFIG_DLOPEN:-1}" cargo build --locked --release --bin gen --bin vis)
gen="$work/tools/target/release/gen"
vis="$work/tools/target/release/vis"
python3 "$src/make_study.py" check_unoptimized_full.cpp
python3 "$src/fast_patch.py" check_unoptimized_full.cpp check_solver.cpp
cmp check_solver.cpp "$src/four_window_study.cpp"
sed 's/^#define AHC050_WINDOW_ARM 4$/#define AHC050_WINDOW_ARM 2/' check_solver.cpp > check_submission.cpp
cmp check_submission.cpp "$src/final_solver.cpp"
"$cxx" -std=c++23 "$src/independent.cpp" -o independent
"$cxx" -std=c++23 "$src/unit_window.cpp" -o unit
"$cxx" -std=c++23 "$src/incumbent.cpp" -o incumbent
"$cxx" -std=c++23 -DAHC050_WINDOW_ARM=0 "$src/final_solver.cpp" -o fast_initial
for w in 2 4; do
    "$cxx" -std=c++23 -DAHC050_WINDOW_DIAG -DAHC050_WINDOW_ARM="$w" "$src/unoptimized_study.cpp" -o "slow$w"
    "$cxx" -std=c++23 -DAHC050_WINDOW_DIAG -DAHC050_WINDOW_ARM="$w" -DAHC050_WINDOW_MAX_PASSES=48 "$src/final_solver.cpp" -o "devfast$w"
    "$cxx" -std=c++23 -DAHC050_WINDOW_DIAG -DAHC050_WINDOW_ARM="$w" "$src/final_solver.cpp" -o "full$w"
done
"$cxx" -std=c++23 "$src/four_window_study.cpp" -o bare4
"$cxx" -std=c++23 "$src/final_solver.cpp" -o bare2
taskset -c "$cpu" ./unit | tee unit.txt
for suite in dev holdout bare; do
    "$gen" "$src/$suite-seeds.txt" -d "$suite-in" -v > "$suite-input.csv"
done
run(){
    local phase="$1" suite="$2"
    shift 2
    taskset -c "$cpu" python3 "$src/benchmark.py" "$vis" "$work/independent" "$suite-in" "$suite-input.csv" "$phase" "$@"
}
run dev dev incumbent=incumbent adjacent=slow2 four=slow4
run fast-dev dev incumbent=incumbent fast_init=fast_initial adjacent=devfast2 four=devfast4
run holdout holdout incumbent=fast_initial adjacent=full2 four=full4
run bare bare incumbent=fast_initial adjacent=bare2 four=bare4
python3 "$src/compare.py" {dev,fast-dev,holdout,bare}/results.csv
