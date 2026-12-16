#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
out="${1:-../bin}"
mkdir -p "$out"
python3 bundle_v2.py
python3 bundle_late.py
flags=(-DAHC017_WARM_RESTARTS=2 -DAHC017_DIAG=1)
g++ -std=gnu++23 engine-repriced.cpp "${flags[@]}" -DAHC017_BYPASS_ARM=10 -DAHC017_MODE=0 -DAHC017_BYPASS_INIT_ONLY=1 -o "$out/match-cut-init"
g++ -std=gnu++23 engine-repriced.cpp "${flags[@]}" -DAHC017_BYPASS_ARM=11 -DAHC017_MODE=0 -DAHC017_BYPASS_INIT_ONLY=1 -o "$out/match-refit-init"
g++ -std=gnu++23 engine-restarts.cpp "${flags[@]}" -DAHC017_MODE=0 -o "$out/hard-init"
g++ -std=gnu++23 engine-late.cpp "${flags[@]}" -DAHC017_BYPASS_ARM=10 -o "$out/match-late"
g++ -std=gnu++23 engine-late.cpp "${flags[@]}" -DAHC017_BYPASS_ARM=10 -DAHC017_LATE_SHADOW=1 -o "$out/match-late-shadow"
