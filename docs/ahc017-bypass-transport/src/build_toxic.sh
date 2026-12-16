#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
out="${1:-../bin}"
mkdir -p "$out"
python3 bundle.py
for it in match-toxic=13 match-toxic-shadow=14; do
 name="${it%=*}"; arm="${it#*=}"
 g++ -std=gnu++23 engine-toxic.cpp -DAHC017_WARM_RESTARTS=2 -DAHC017_DIAG=1 "-DAHC017_BYPASS_ARM=$arm" -o "$out/$name"
done
