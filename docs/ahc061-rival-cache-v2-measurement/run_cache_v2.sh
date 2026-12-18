#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
lock=${AHC061_LOCK:-/workspace/scratch/8f8fad9a9fb7/ahc-research-recovery-20261217/benchmark.lock}
for k in 12 16 20; do
 for rep in 0 1 2; do
     (
         flock -x 7
         order=(); ((rep%2==0)) || order=(--reverse)
         taskset -c "${AHC061_CPU:-6}" python3 -B tools/bench_cpu.py official/target/release/tester historical/guard "runs/cache-v2-fixed-$k-r$rep" \
         --start "$k" --end "$((k+4))" "${order[@]}" outside=build/strong-study,6,44,7,8,1700 \
         on=build/rival-share-1,6,44,7,8,1700 boundary=build/rival-v2-boundary,6,44,7,8,1700 \
         maximum=build/rival-v2-maximum,6,44,7,8,1700
     ) 7<"$lock"
 done
done
