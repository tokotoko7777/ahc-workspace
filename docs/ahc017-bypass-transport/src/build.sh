#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
out="${1:-../bin}"
mkdir -p "$out"
python3 bundle0.py
python3 bundle.py
build(){ local name="$1" src="$2"; shift 2; g++ -std=gnu++23 "$src" "$@" -o "$out/$name"; }
r=(-DAHC017_WARM_RESTARTS=2)
build independent score_fast.cpp &
build probe-tests test_bypass.cpp &
build old frozen14.cpp &
build old-init frozen14.cpp -DAHC017_BUILD_ONLY=1 &
build hard engine-restarts.cpp "${r[@]}" &
build hard-extra engine-restarts.cpp "${r[@]}" -DAHC017_TOTAL_MS=4450 &
build archived engine-restarts.cpp -DAHC017_MODE=0 -DAHC017_MONOTONE=0 &
wait
for item in one=1 multiple=2 partial=3 random=4 shadow=5; do
 name="${item%=*}"; mode="${item#*=}"; 
 build "$name" engine-bypass.cpp "${r[@]}" "-DAHC017_BYPASS_ARM=$mode" &
done
wait
for item in one=1 multiple=2 partial=3 random=4; do
 name="${item%=*}"; mode="${item#*=}";
 build "$name-init" engine-bypass.cpp "${r[@]}" "-DAHC017_BYPASS_ARM=$mode" -DAHC017_BUILD_ONLY=1 -DAHC017_BYPASS_INIT_ONLY=1 &
done
wait
