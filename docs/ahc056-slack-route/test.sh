#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
g++ -std=gnu++23 source/unit.cpp -o "$d/unit"
"$d/unit"
g++ -std=gnu++23 source/priceunit.cpp -o "$d/priceunit"
"$d/priceunit"
for a in base layer mix rescue; do g++ -std=gnu++23 "source/$a.cpp" -o "$d/$a";done
PYTHONPYCACHEPREFIX="$d/pyc" python3 -m py_compile build.py build_refine.py cases.py run.py verify.py pair_run.py fixed_run.py slack_report.py
