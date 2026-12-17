#!/usr/bin/env bash
# bash build_arms.sh OUT CPU
set -euo pipefail
h=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1";b=$(realpath "$1")
taskset -pc "${2:-0}" $$ >/dev/null
cd "$h"
cc(){ g++ -std=gnu++23 "$@"; }
python3 -B build.py "$b/kernel.cpp"
cc "$b/kernel.cpp" -DAHC017_DIAG -DAHC017_STUDY -DAHC017_TOTAL_MS=4450 -DAHC017_REPAIR_MS=1250 -o "$b/study"
cc frozen14.cpp -DAHC017_DIAG -o "$b/old"
cc frozen-hard.cpp -DAHC017_DIAG -DAHC017_TOTAL_MS=4450 -o "$b/hard"
cc score_fast.cpp -o "$b/score"
cc -I"$b" test_envelope.cpp -o "$b/test_envelope"
cc -I"$b" fixed_work.cpp -o "$b/fixed_work"
sha256sum "$b"/{kernel.cpp,study,old,hard,score}
