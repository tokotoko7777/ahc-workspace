#!/usr/bin/env bash
set -euo pipefail
r="$(cd "$(dirname "$0")" && pwd)"
gen="$(realpath "${1:?official gen}")"
vis="$(realpath "${2:?official vis}")"
out="$(realpath -m "${3:?new results directory}")"
pin=()
if [[ -n "${4-}" ]]; then pin=(taskset -c "$4"); fi
old=()
if [[ -n "${5-}" ]]; then old=("$(realpath "$5")"); fi
mkdir -p "$out/bin"
g++ -std=c++23 -DAHC011_TREE_INVENTORY=0 "$r/submission_v1.cpp" -o "$out/bin/endmatch"
g++ -std=c++23 "$r/submission_v1.cpp" -o "$out/bin/tree_inventory"
g++ -std=c++23 "$r/test.cpp" -o "$out/bin/test"
"${pin[@]}" "$out/bin/test" | tee "$out/test.log"
"${pin[@]}" python3 -B "$r/benchmark.py" "$gen" "$vis" "$out" "$r" "$out/bin/endmatch" "$out/bin/tree_inventory" "${old[@]}"
