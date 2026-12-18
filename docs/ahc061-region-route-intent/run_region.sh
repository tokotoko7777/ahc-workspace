#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
lock=${AHC061_LOCK:-/workspace/scratch/8f8fad9a9fb7/ahc-research-recovery-20261217/benchmark.lock}
test ${1:-12} -ge 12
for ((start=${2:-0}; start<${1:-12}; start+=4)); do
    (
        flock -x 7
        taskset -c "${AHC061_CPU:-6}" python3 -B tools/bench.py official/target/release/tester historical/guard "runs/region-$start" \
        --start "$start" --end "$((start+4<${1:-12}?start+4:${1:-12}))" old=build/old strong=build/strong more=build/more \
        shadow=build/region-2 route=build/region-1
    ) 7<"$lock"
done
