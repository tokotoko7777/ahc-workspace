#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
sha256sum -c results/dev2-binding.sha256 >/dev/null
o=../ahc023_joint_temporal_routes_20261216/official
python3 src/bench.py "$o/bin/release/vis" dev/dev2 results/dev2.csv incumbent=bin/incumbent longtail=bin/longtail graph-lazy=bin/graph-lazy early-dual=bin/early-dual early-keepone=bin/early-keepone early-preserve=bin/early-preserve early-oldfootprint=bin/early-oldfootprint early-preserve-shadow=bin/early-preserve-shadow --cpu 0 --max-t 1.9 --save dev/dev2/out --resume
