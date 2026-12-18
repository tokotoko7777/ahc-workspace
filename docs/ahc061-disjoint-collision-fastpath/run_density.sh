#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
lock=${AHC061_LOCK:-/workspace/scratch/8f8fad9a9fb7/ahc-research-recovery-20261217/benchmark.lock}
for k in 12 16 20; do
 (
    flock -x 7
    taskset -c "${AHC061_CPU:-6}" python3 -B tools/bench_density.py official/target/release/tester historical/guard "runs/risk-density-$k" \
     --start "$k" --end "$((k+4))" diagnostic=build/risk-density,6,44,7,8,1700
 ) 7<"$lock"
done
