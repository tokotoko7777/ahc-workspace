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
python3 "$src/make_study.py" check_solver.cpp
cmp check_solver.cpp "$src/final_solver.cpp"
"$cxx" -std=c++23 "$src/incumbent.cpp" -o legacy
"$cxx" -std=c++23 "$src/unit_pool.cpp" -o unit
for v in warm:0 fixed:1 flexible:2; do
  "$cxx" -std=c++23 -DAHC053_FINE_DIAG -DAHC053_FINE_ARM="${v#*:}" "$src/final_solver.cpp" -o "${v%:*}"
done
"$cxx" -std=c++23 "$src/final_solver.cpp" -o bare_flexible
"$cxx" -std=c++23 -DAHC053_FINE_ARM=1 "$src/final_solver.cpp" -o bare_fixed
taskset -c "$cpu" ./unit | tee unit.txt
for s in dev holdout bare; do "$gen" "$src/$s-seeds.txt" -d "$s-in"; done
for s in dev holdout; do
    taskset -c "$cpu" python3 "$src/benchmark.py" "$tester" "$s-in" "$src/$s-seeds.txt" "$s" legacy=legacy warm=warm fixed=fixed flexible=flexible
done
taskset -c "$cpu" python3 "$src/benchmark.py" "$tester" "bare-in" "$src/bare-seeds.txt" "bare" legacy=legacy warm=warm fixed=bare_fixed flexible=bare_flexible
taskset -c "$cpu" python3 "$src/verify_protocol.py" bare_flexible dev-in/0000.txt bare-in/0000.txt | tee protocol.txt
python3 "$src/compare.py" {dev,holdout,bare}/results.csv
