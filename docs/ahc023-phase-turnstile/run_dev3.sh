#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
o=../ahc023_joint_temporal_routes_20261216/official
[ -s results/dev2.csv ] && [ "$(wc -l < results/dev2.csv)" -eq 193 ]
if [ ! -s results/dev3-binding.sha256 ]; then
 python3 src/cohorts.py "$o/bin/release/gen" "$o/system-seeds.txt" dev dev3
 sha256sum bin/{longtail,graph-lazy,early-preserve,quotient-80,quotient-120,quotient-shadow-120,quotient-oldfootprint,early-keepone} dev/dev3/manifest.json > results/dev3-binding.sha256
fi
sha256sum -c results/dev3-binding.sha256 >/dev/null
if [ -f results/dev3.csv ] && [ ! -s results/dev3.csv ]; then mv results/dev3.csv results/dev3-interrupted-empty.csv; fi
python3 src/bench.py "$o/bin/release/vis" dev/dev3 results/dev3.csv longtail=bin/longtail graph-lazy=bin/graph-lazy early-preserve=bin/early-preserve quotient-80=bin/quotient-80 quotient-120=bin/quotient-120 quotient-shadow-120=bin/quotient-shadow-120 quotient-oldfootprint=bin/quotient-oldfootprint early-keepone=bin/early-keepone --cpu 0 --max-t 1.9 --save dev/dev3/out --resume
