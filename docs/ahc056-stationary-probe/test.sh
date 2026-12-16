#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
g++ -std=gnu++23 source/unit.cpp -o "$d/unit"
"$d/unit"
for a in base more window double; do g++ -std=gnu++23 "source/$a.cpp" -o "$d/$a";done
PYTHONPYCACHEPREFIX="$d/pyc" python3 -m py_compile build.py cases.py run.py fixed_run.py report.py verify.py
