#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
out="${1:-../bin}"
mkdir -p "$out"
python3 bundle_v2.py
python3 bundle_dense.py
flags=(-DAHC017_WARM_RESTARTS=2 -DAHC017_DIAG=1 -DAHC017_BYPASS_ARM=10)
g++ -std=gnu++23 engine-dense.cpp "${flags[@]}" -o "$out/match-dense3"
g++ -std=gnu++23 engine-dense.cpp "${flags[@]}" -DAHC017_BYPASS_TRIES=6 -o "$out/match-dense6"
g++ -std=gnu++23 engine-dense.cpp "${flags[@]}" -DAHC017_BYPASS_TRIES=6 -DAHC017_DENSE_SHADOW=1 -o "$out/match-dense6-shadow"
g++ -std=gnu++23 engine-repriced.cpp "${flags[@]}" -DAHC017_BYPASS_TRIES=6 -o "$out/match-flow6"
