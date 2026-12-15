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
    curl -fsSL --retry 2 https://img.atcoder.jp/ahc053/Q405bDmv.zip -o official.zip
fi
printf '%s  %s\n' aa3f21701a4e4c881e1bab6961cc4e1276a8e9df8821c96d13c3b4cd060ee04b official.zip | sha256sum -c -
if [[ ! -f tools/Cargo.toml ]]; then unzip -q official.zip; fi
(cd tools && cargo build --locked --release --bin gen --bin tester)
gen="$work/tools/target/release/gen"
tester="$work/tools/target/release/tester"
python3 "$src/make_study.py" check.cpp
cmp check.cpp "$src/final_solver.cpp"
"$cxx" -std=c++23 "$src/prior.cpp" -o v1
"$cxx" -std=c++23 "$src/unit_cross.cpp" -o unit
for v in warm:0 fine:1 cross:2 only:3; do
    "$cxx" -std=c++23 -DAHC053_CROSS_DIAG -DAHC053_CROSS_ARM="${v#*:}" "$src/final_solver.cpp" -o "${v%:*}"
done
"$cxx" -std=c++23 "$src/final_solver.cpp" -o bare_cross
"$cxx" -std=c++23 -DAHC053_CROSS_ARM=1 "$src/final_solver.cpp" -o bare_fine
taskset -c "$cpu" ./unit | tee unit.txt
for s in dev holdout bare; do
    "$gen" "$src/$s-seeds.txt" -d "$s-in"
done
for s in dev holdout; do
    taskset -c "$cpu" python3 "$src/benchmark.py" "$tester" "$s-in" "$src/$s-seeds.txt" "$s" v1=v1 warm=warm only=only fine=fine cross=cross
done
taskset -c "$cpu" python3 "$src/benchmark.py" "$tester" "bare-in" "$src/bare-seeds.txt" "bare" v1=v1 warm=warm bare_fine=bare_fine bare_cross=bare_cross
taskset -c "$cpu" python3 "$src/verify_protocol.py" bare_cross dev-in/0000.txt bare-in/0000.txt | tee protocol.txt
python3 "$src/compare.py" {dev,holdout,bare}/results.csv
