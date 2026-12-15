#!/usr/bin/env bash
set -euo pipefail
tool=$(realpath "$1")
official="${2:-}"
if [[ -n "$official" ]]; then official=$(realpath "$official"); fi
root=$(cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
cd "$work"
echo "results: $work"
cxx="${CXX:-g++}"
compile(){ local out=$1; shift; "$cxx" -std=gnu++23 "$@" "$root/candidate.cpp" -o "$out"; }
compile main
compile fast -DBUDGET_MS=135
compile random320 -DMODE=0 -DPOST_MODE=0
compile random135 -DMODE=0 -DPOST_MODE=0 -DBUDGET_MS=135
compile cached320 -DPOST_MODE=0
compile cached135 -DPOST_MODE=0 -DBUDGET_MS=135
"$cxx" -std=gnu++23 -DAHC072_BATCH=1 "$root/legacy.cpp" -o legacy
"$cxx" -std=gnu++23 "$root/kernel_test.cpp" -o kernel
./kernel
testit(){ python3 "$root/verify.py" "$tool" "$@"; }
testit short.csv held legacy=legacy random=random135 cached=cached135 frozen=fast
testit confirm.csv confirm legacy=legacy random=random320 cached=cached320 frozen=main
if [[ -n "$official" ]]; then
  testit distributed.csv distributed legacy=legacy frozen=main --inputs "$official"
fi

