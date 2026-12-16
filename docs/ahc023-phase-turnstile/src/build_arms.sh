#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
python3 build_turn.py
for arm in late-dual:1:0 late-keepone:6:0 late-two:3:0 late-shadow:4:0 early-dual:1:1 early-keepone:6:1 early-shadow:4:1; do
 name="${arm%%:*}"; rest="${arm#*:}"; opt="${rest%:*}"; early="${rest#*:}"
 g++ -std=gnu++23 engine-turn.cpp -DA23_TURN_ARM="$opt" -DA23_MODE_STAGE_EARLY="$early" -o "../bin/$name"
done
g++ -std=gnu++23 engine-turn.cpp -DA23_MODE_PROBE_TREE=1 -o ../bin/tree-only
