#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
lock=${AHC061_LOCK:-/workspace/scratch/8f8fad9a9fb7/ahc-research-recovery-20261217/benchmark.lock}
for k in 12 16 20; do
 for rep in 0 1 2; do
 (
    flock -x 7
    order=(); ((rep%2==0)) || order=(--reverse)
    taskset -c "${AHC061_CPU:-6}" python3 -B tools/bench_self.py official/target/release/tester historical/guard "runs/risk-fixed-$k-r$rep" \
     --start "$k" --end "$((k+4))" "${order[@]}" dense=build/risk-fixed-0,6,44,7,8,1700 \
     sparse=build/risk-fixed-1,6,44,7,8,1700 hybrid=build/risk-fixed-2,6,44,7,8,1700 empty=build/risk-fixed-3,6,44,7,8,1700
 ) 7<"$lock"
 done
done
