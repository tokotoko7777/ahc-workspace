#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
g++ -std=gnu++23 source/unit.cpp -o "$d/unit"
"$d/unit"
g++ -std=gnu++23 source/base.cpp -o "$d/base"
g++ -std=gnu++23 source/chooseCap.cpp -o "$d/choose"
g++ -std=gnu++23 source/chooseJoint.cpp -o "$d/joint"
PYTHONPYCACHEPREFIX="$d/pc" python3 -m py_compile cases.py run.py fixed.py afixed.py group_report.py gate.py conflict_bound.py verify.py
