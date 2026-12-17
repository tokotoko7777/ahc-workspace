#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
c=${1:-0}
for i in 19 20 21 22 23;do taskset -c "$c" python3 tests/run_cases.py d2_nat rerun2 old_audit fast speed twice broad broad_shadow --shards 24 --shard "$i";done
for i in 0 1;do taskset -c "$c" python3 tests/run_cases.py d3_nat rerun3 old_audit speed scope diverse reserve fused full --shards 24 --shard "$i";done
