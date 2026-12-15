#!/usr/bin/env bash
set -euo pipefail
tool=$(realpath "$1")
official="${2:-}"
if [[ -n "$official" ]]; then official=$(realpath "$official"); fi
root=$(cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
cd "$work"; echo "results: $work"
cxx="${CXX:-g++}"
build(){ local name=$1; shift; "$cxx" -std=gnu++23 "$@" "$root/candidate.cpp" -o "$name"; }
build candidate
build cand190 -DBUDGET_MS=190
build distinct190 -DBUDGET_MS=190 -DTUNE_MODE=0 -DGEOMETRY=1
build distinct450 -DTUNE_MODE=0 -DGEOMETRY=1
build one450 -DTUNE_MODE=0 -DGEOMETRY=0
build nopin190 -DBUDGET_MS=190 -DENABLE_PIN=0
build nopin450 -DENABLE_PIN=0
"$cxx" -std=gnu++23 -DAHC073_DOUBLE=1 "$root/legacy.cpp" -o legacy
"$cxx" -std=gnu++23 "$root/test_geometry.cpp" -o test
"$cxx" -std=gnu++23 "$root/bench_sweep.cpp" -o sweep
./test
./sweep
bench(){ python3 "$root/verify.py" "$tool" "$@"; }
bench held190.csv held distinct=distinct190 no_pin=nopin190 full=cand190
bench held450.csv normal one=one450 distinct=distinct450 no_pin=nopin450 full=candidate
if [[ -n "$official" ]]; then
  bench distributed.csv distributed legacy=legacy distinct=distinct450 full=candidate --inputs "$official"
fi

