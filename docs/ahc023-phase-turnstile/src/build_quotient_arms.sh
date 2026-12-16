#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
python3 build_quotient.py
for arm in quotient-80:8:80 quotient-120:8:120 quotient-shadow-120:10:120 quotient-oldfootprint:9:80; do
 name="${arm%%:*}"; rest="${arm#*:}"; opt="${rest%:*}"; count="${rest#*:}"
 g++ -std=gnu++23 engine-quotient.cpp -DA23_TURN_ARM="$opt" -DA23_MODE_STAGE_EARLY=1 -DA23_TURN_LIMIT="$count" -o "../bin/$name"
done
