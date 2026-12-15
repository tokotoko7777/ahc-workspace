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
solve="$root/candidate.cpp"
build(){ local name=$1; shift; "$cxx" -std=gnu++23 "$@" "$solve" -o "$name"; }
bench(){ python3 "$root/verify.py" "$tool" "$@"; }

build normal
build extra -DRUN_KIND=1 -DBUDGET_MS=250
build locked250 -DBUDGET_MS=250
build uniform -DNEUTRAL_PATCH=0 -DBUDGET_MS=250
build fixed0 -DNEUTRAL_PATCH=0 -DPATCH_MODE=0 -DFIXED_WINDOWS=768
build fixed1 -DNEUTRAL_PATCH=0 -DPATCH_MODE=1 -DFIXED_WINDOWS=768
for a in 0 1; do
  "$cxx" -std=gnu++23 -DPATCH_MODE=$a "$root/differential.cpp" -o "./diff$a"
  "./diff$a"
done
bench fixed.csv fixed dense=fixed0 sparse=fixed1 --require-equal
bench heldout250.csv held extra=extra uniform=uniform neutral=locked250
if [[ "$mode" != quick ]]; then
  build norm_extra -DRUN_KIND=1
  build norm_uniform -DNEUTRAL_PATCH=0
  bench heldout1700.csv full extra=norm_extra uniform=norm_uniform neutral=normal
fi
if [[ "$mode" == all ]]; then
  build old -DRUN_KIND=0 -DNEUTRAL_PATCH=0
  bench distributed.csv distributed legacy=old neutral=normal --inputs "$official_inputs"
  build kernel -DNEUTRAL_PATCH=0 -DCHECK_EXACT=1 -DFIXED_WINDOWS=80 -DPATCH_SCHEDULE=2 -DTARGET_PREFIX=1
  bench kernel-check.csv fixed full_replay=kernel --stop 8
fi

