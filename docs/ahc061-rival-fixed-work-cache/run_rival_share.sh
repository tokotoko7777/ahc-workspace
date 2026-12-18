#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
lock=${AHC061_LOCK:-/workspace/scratch/8f8fad9a9fb7/ahc-research-recovery-20261217/benchmark.lock}
for k in 0 4 8; do
 for rep in 0 1 2; do
 (
    flock -x 7
    order=(); ((rep%2==0)) || order=(--reverse)
    taskset -c "${AHC061_CPU:-6}" python3 -B tools/bench.py official/target/release/tester historical/guard "runs/share-fixed-$k-r$rep" \
    --start "$k" --end "$((k+4))" "${order[@]}" outside=build/strong-study,6,44,7,8,1700 \
    off=build/rival-share-0,6,44,7,8,1700 on=build/rival-share-1,6,44,7,8,1700
 ) 7<"$lock"
 done
done
