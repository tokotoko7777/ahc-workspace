#!/usr/bin/env bash
set -euo pipefail
p="$(cd "$(dirname "$0")" && pwd)"
t="$(realpath "$1")"; o="$(realpath "$2")"; w="$(realpath -m "$3")"; cp="${4:-0}"; cxx="${CXX:-g++}"
mkdir -p "$w"
"$cxx" -std=gnu++23 -DBUDGET_MS=320 -DMIX_KIND=0 -DMIX_FRESH_CONTROL=1 "$p/incumbent.cpp" -o "$w/pure"
"$cxx" -std=gnu++23 "$p/fixed.cpp" -o "$w/fixed"
for a in base kernel cached; do
    case "$a" in base) bits=0;; kernel)bits=7;; cached)bits=15;; esac
    "$cxx" -std=gnu++23 -DPATCH_MODE=1 -DPATCH_NEUTRAL=0 -DSINGLE_BRIDGE=0 -DPATCH_SPEED="$bits" "$p/fixed_patch.cpp" -o "$w/$a"
done
python3 -B "$p/generate.py" "$t" "$o/seeds" "$w/windows" windows
diff -u "$p/seeds/windows.csv" "$w/windows/meta.csv"
taskset -c "$cp" python3 -B "$p/fixed_cases.py" "$t" "$w/windows" "$w/pure" "$w/fixed" "$w/windows.csv"
taskset -c "$cp" python3 -B "$p/patch_bench.py" "$w/windows" "$w/pure" "$w/base" "$w/kernel" "$w/cached" "$w/patch.csv"
