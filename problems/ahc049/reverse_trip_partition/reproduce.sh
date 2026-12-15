#!/usr/bin/env bash
set -euo pipefail
[[ $# == 2 ]]
root="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$1"
cd "$1"
work="$PWD"
cpu="$2"
if [[ ! -f official.zip ]]; then
    curl -fsSL --retry 2 https://img.atcoder.jp/ahc049/LDUZCjLO.zip -o official.zip
fi
printf '%s  %s\n' 6a76f776bfe8c8ebd9f909afdb23149c6fbcd9a38922edb9d0c9a1a70ac39ecc official.zip | sha256sum -c -
if [[ ! -f tools/Cargo.toml ]]; then unzip -q official.zip; fi
(cd tools && cargo build --locked --release --bin gen --bin vis)
gen="$work/tools/target/release/gen"
vis="$work/tools/target/release/vis"
cxx="${CXX:-g++}"
"$cxx" -std=c++23 "$root/incumbent.cpp" -o saved
"$cxx" -std=c++23 "$root/unit_reverse.cpp" -o unit
for v in warm:0 reorder:1 pairs:2 wide:3 init_hybrid:4; do
    "$cxx" -std=c++23 -DAHC049_ARM="${v#*:}" -DAHC049_DIAGNOSTIC "$root/pairs_first_study.cpp" -o "${v%:*}"
done
"$cxx" -std=c++23 -DAHC049_DIAGNOSTIC "$root/unfiltered_study.cpp" -o classic
"$cxx" -std=c++23 -DAHC049_ARM=5 -DAHC049_DIAGNOSTIC "$root/unfiltered_study.cpp" -o moveswap
"$cxx" -std=c++23 -DAHC049_DIAGNOSTIC "$root/membership_filter_study.cpp" -o filtered
"$cxx" -std=c++23 -DAHC049_DIAGNOSTIC "$root/final_solver.cpp" -o transposed
"$cxx" -std=c++23 "$root/final_solver.cpp" -o bare_hybrid
sed -e 's/^#define AHC049_ARM 4$/#define AHC049_ARM 5/' "$root/final_solver.cpp" > bare_move.cpp
"$cxx" -std=c++23 bare_move.cpp -o bare_move
taskset -c "$cpu" ./unit | tee unit.txt
for name in dev holdout bare; do
    "$gen" "$root/$name-seeds.txt" -d "$name-in" -v > "$name-input.csv"
done
run() {
    local phase="$1" cases="$2"
    shift 2
    taskset -c "$cpu" python3 "$root/benchmark.py" "$vis" "$cases-in" "$cases-input.csv" "$phase" "$@"
}
run dev dev saved=saved warm=warm reorder=reorder pairs=pairs wide=wide hybrid=init_hybrid
run local-dev dev move_swap=moveswap hybrid=classic
run holdout holdout saved=saved warm=warm reorder=reorder pairs=pairs wide=wide move_swap=moveswap hybrid=classic
run speed-hold holdout old_dp=classic filtered=filtered
run transpose-hold holdout old_dp=classic transposed=transposed
run bare bare saved=saved move_swap=bare_move hybrid=bare_hybrid
python3 "$root/compare.py" {dev,local-dev,holdout,speed-hold,transpose-hold,bare}/results.csv
