#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
lock=${AHC061_LOCK:-/workspace/scratch/8f8fad9a9fb7/ahc-research-recovery-20261217/benchmark.lock}
for start in 0 4 8 12 16 20 24 28 32; do
 (
   flock -x 7
   taskset -c "${AHC061_CPU:-6}" python3 -B tools/bench_cpu.py official/target/release/tester historical/pilot "runs/gibbs-pilot-$start" \
       --start "$start" --end "$((start+4))" old=build/old strong=build/strong more=build/more \
       shadow=build/gibbs-shadow gibbs=build/gibbs-1
 ) 7<"$lock"
done
