#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
out="${1:-../bin}"
mkdir -p "$out"
python3 bundle0.py
python3 bundle_v1.py
python3 bundle_v2.py
python3 bundle.py
base=(-DAHC017_DIAG=1 -DAHC017_WARM_RESTARTS=2)
fixed=(-DAHC017_FIXED_PROPOSALS=14000)
build(){ local name="$1" src="$2"; shift 2; g++ -std=gnu++23 "$src" "$@" -o "$out/$name"; }
build old-fixed frozen14.cpp -DAHC017_DIAG=1 "${fixed[@]}"
build hard-fixed engine-restarts.cpp "${base[@]}" "${fixed[@]}"
for it in one=1 multiple=2 partial=3 random=4 shadow=5; do
 name="${it%=*}"; arm="${it#*=}"
 build "$name-fixed" engine-bypass.cpp "${base[@]}" "${fixed[@]}" -DAHC017_BYPASS_ARM="$arm"
done
for it in match=6 match-shadow=7 match-witness=8 match-smallgroups=9; do
 name="${it%=*}"; arm="${it#*=}"
 build "$name" engine-batch.cpp "${base[@]}" -DAHC017_BYPASS_ARM="$arm"
 build "$name-fixed" engine-batch.cpp "${base[@]}" "${fixed[@]}" -DAHC017_BYPASS_ARM="$arm"
done
for it in match-cut=10 match-refit=11 match-refit-shadow=12; do
 name="${it%=*}"; arm="${it#*=}"
 build "$name" engine-repriced.cpp "${base[@]}" -DAHC017_BYPASS_ARM="$arm"
 build "$name-fixed" engine-repriced.cpp "${base[@]}" "${fixed[@]}" -DAHC017_BYPASS_ARM="$arm"
done
build match-tests test_match.cpp
