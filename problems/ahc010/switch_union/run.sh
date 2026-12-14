#!/usr/bin/env bash
set -euo pipefail
r="$(cd "$(dirname "$0")" && pwd)"
base="$(realpath "${1:?frozen main.cpp}")"
degree="$(realpath "${2:?frozen degree-two-components.hpp}")"
patch="$(realpath "${3:?frozen contracted-patch.hpp}")"
gen="$(realpath "${4:?official gen}")"
vis="$(realpath "${5:?official vis}")"
out="$(realpath -m "${6:?scratch results folder}")"
pin=()
if [[ -n "${7-}" ]]; then pin=(taskset -c "$7"); fi
mkdir -p "$out"
python3 -B "$r/make_solver.py" "$base" "$degree" "$patch" "$r" > "$out/submission.cpp"
g++ -std=c++23 -DAHC010_SWITCH_UNION=0 "$out/submission.cpp" -o "$out/baseline"
g++ -std=c++23 "$out/submission.cpp" -o "$out/switch_union"
g++ -std=c++23 -I "$out" "$r/test.cpp" -o "$out/test"
"${pin[@]}" "$out/test" | tee "$out/test.log"
"${pin[@]}" python3 -B "$r/benchmark.py" "$gen" "$vis" "$out" "$out/baseline" "$out/switch_union" "$r"
