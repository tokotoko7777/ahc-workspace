#!/usr/bin/env bash
set -euo pipefail
tool=$(realpath "$1")
mode="${2:-quick}"
if [[ "$mode" == all ]]; then official_inputs=$(realpath "$3"); fi
root=$(cd -- "$(dirname -- "$0")" && pwd)
dest=$(mktemp -d)
echo "results: $dest"
cd "$dest"
cxx="${CXX:-g++}"
build(){ local name=$1; shift; "$cxx" -std=gnu++23 "$@" "$root/candidate.cpp" -o "$name"; }
legacy(){ local name=$1; shift; "$cxx" -std=gnu++23 "$@" "$root/legacy_beam.cpp" -o "$name"; }
bench(){ python3 "$root/verify.py" "$tool" "$@"; }

legacy old250 -DAHC071_TIME_LIMIT=0.275
build new250 -DAHC071_TIME_LIMIT=0.275
build focus250 -DAHC071_TIME_LIMIT=0.275 -DCHAIN_MODE=2
"$cxx" -std=gnu++23 "$root/kernel_test.cpp" -o test
./test
"$cxx" -std=gnu++23 "$root/library-proposal/test.cpp" -o libtest
./libtest
bench held250.csv held legacy=old250 fast=new250 focused=focus250
if [[ "$mode" != quick ]]; then
  legacy old1700 -DAHC071_TIME_LIMIT=1.725
  build new1700
  build stack1700 -DSTACK_MODE=1
  bench held1700.csv full legacy=old1700 fast=new1700 stack=stack1700
fi
if [[ "$mode" == all ]]; then
  bench distributed.csv distributed legacy=old1700 fast=new1700 --inputs "$official_inputs"
fi

