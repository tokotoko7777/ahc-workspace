#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
(cd source; sha256sum -c ../SOURCE_SHA256SUMS)
python3 -B shadow_source.py source/chooseCap.cpp "$w/shadow.cpp"
cmp source/shadow.cpp "$w/shadow.cpp"
for a in base more more255 chooseCap shadow; do g++ -std=gnu++23 "source/$a.cpp" -o "$w/$a"; done
PYTHONPYCACHEPREFIX="$w/pyc" python3 -m py_compile cases.py run.py verify.py gate.py shadow_source.py
