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
    curl -fsSL --retry 2 https://img.atcoder.jp/ahc052/ZN1uhrbm.zip -o official.zip
fi
printf '%s  %s\n' cfc51f8a0bffa1c9513024a82fa1dfc99cdf44ee1484df471ecea9d295825809 official.zip | sha256sum -c -
if [[ ! -e tools/Cargo.toml ]]; then unzip -q official.zip; fi
(cd tools && cargo build --locked --release --bin gen --bin vis)
gen="$work/tools/target/release/gen"
vis="$work/tools/target/release/vis"
python3 "$src/make_study.py" rebuilt.cpp
cmp rebuilt.cpp "$src/final_solver.cpp"
"$cxx" -std=c++23 "$src/incumbent.cpp" -o legacy
"$cxx" -std=c++23 "$src/unit_editor.cpp" -o unit
"$cxx" -std=c++23 "$src/fixed_work.cpp" -o fixed_work
for v in incumbent:0 restart:1 editor:2 greedy:3; do
    "$cxx" -std=c++23 -DAHC052_EDIT_DIAG -DAHC052_EDIT_ARM="${v#*:}" "$src/final_solver.cpp" -o "${v%:*}"
done
"$cxx" -std=c++23 "$src/final_solver.cpp" -o bare_editor
"$cxx" -std=c++23 -DAHC052_EDIT_ARM=1 "$src/final_solver.cpp" -o bare_restart
taskset -c "$cpu" ./unit | tee unit.txt
for suite in dev holdout bare; do
    "$gen" "$src/$suite-seeds.txt" -d "$suite-in" -v > "$suite-input.csv"
done
run() {
    local mode="$1" suite="$2"
    shift 2
    taskset -c "$cpu" python3 "$src/benchmark.py" "$vis" "$suite-in" "$suite-input.csv" "$mode" "$@"
}
run dev dev legacy=legacy incumbent=incumbent greedy=greedy restart=restart editor=editor
for case in 0000 0001 0002 0003; do
    printf '%s ' "$case"
    taskset -c "$cpu" ./fixed_work "dev-in/$case.txt" "dev/incumbent/$case.txt" 40000
done | tee fixed-work.txt
run holdout holdout legacy=legacy incumbent=incumbent greedy=greedy restart=restart editor=editor
run bare bare legacy=legacy incumbent=incumbent restart=bare_restart editor=bare_editor
python3 "$src/compare.py" {dev,holdout,bare}/results.csv
