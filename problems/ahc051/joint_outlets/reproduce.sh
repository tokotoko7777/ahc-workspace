#!/usr/bin/env bash
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1
[[ $# == 2 ]]
src="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$1"
cd "$1"
work="$PWD"
cpu="$2"
cxx="${CXX:-g++}"
if [[ ! -f official.zip ]]; then
    curl -fsSL --retry 2 https://img.atcoder.jp/ahc051/jdd9gfQC.zip -o official.zip
fi
printf '%s  %s\n' 7b6401fb897b9f6909934ebf41a802600c73c74c2cb8999d417fa00701daa054 official.zip | sha256sum -c -
if [[ ! -f tools/Cargo.toml ]]; then unzip -q official.zip; fi
(cd tools && cargo build --locked --release --bin gen --bin vis)
gen="$work/tools/target/release/gen"
vis="$work/tools/target/release/vis"
python3 "$src/make_study.py" check_solver.cpp
cmp check_solver.cpp "$src/final_solver.cpp"
"$cxx" -std=c++23 "$src/incumbent.cpp" -o legacy
"$cxx" -std=c++23 "$src/unit_outlets.cpp" -o unit
for v in warm:0 control:1 joint:2 fixed:3; do
    "$cxx" -std=c++23 -DAHC051_OUTLETS_DIAG -DAHC051_OUTLETS_ARM="${v#*:}" "$src/final_solver.cpp" -o "${v%:*}"
done
"$cxx" -std=c++23 "$src/final_solver.cpp" -o bare_joint
"$cxx" -std=c++23 -DAHC051_OUTLETS_ARM=1 "$src/final_solver.cpp" -o bare_control
taskset -c "$cpu" ./unit | tee unit.txt
for suite in dev holdout bare; do
    "$gen" "$src/$suite-seeds.txt" -d "$suite-in" -v > "$suite-input.csv"
done
run(){
    local phase="$1" suite="$2"
    shift 2
    taskset -c "$cpu" python3 "$src/benchmark.py" "$vis" "$suite-in" "$suite-input.csv" "$phase" "$@"
}
run dev dev legacy=legacy incumbent=warm fixed=fixed control=control joint=joint
run holdout holdout legacy=legacy incumbent=warm fixed=fixed control=control joint=joint
run bare bare legacy=legacy incumbent=warm control=bare_control joint=bare_joint
python3 "$src/compare.py" {dev,holdout,bare}/results.csv
