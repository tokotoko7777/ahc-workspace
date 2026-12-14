#!/usr/bin/env bash
set -euo pipefail
r="$(cd "$(dirname "$0")" && pwd)"
gen="$(realpath "${1:?official gen}")"
vis="$(realpath "${2:?official vis}")"
out="$(realpath -m "${3:?unused output directory}")"
pin=()
if [[ -n "${4-}" ]]; then pin=(taskset -c "$4"); fi
extra=()
if [[ -n "${5-}" ]]; then extra=("archived=$(realpath "$5")"); fi
mkdir -p "$out/bin"
g++ -std=c++23 "$r/exchange.cpp" -o "$out/bin/exchange"
g++ -std=c++23 -DAHC012_REPLACEMENT=0 "$r/exchange.cpp" -o "$out/bin/grid"
g++ -std=c++23 "$r/test.cpp" -o "$out/bin/test"
"${pin[@]}" "$out/bin/test" | tee "$out/tests.log"
"${pin[@]}" python3 -B "$r/benchmark.py" "$gen" "$vis" "$r" "$out" grid="$out/bin/grid" exchange="$out/bin/exchange" "${extra[@]}"
