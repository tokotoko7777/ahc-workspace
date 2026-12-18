#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
lock=${AHC061_LOCK:-/workspace/scratch/8f8fad9a9fb7/ahc-research-recovery-20261217/benchmark.lock}
end=$1
group=$2
for ((start=${3:-0}; start<end; start+=4)); do
    (
        flock -x 7
        taskset -c "${AHC061_CPU:-6}" python3 -B tools/bench.py official/target/release/tester "historical/$group" "runs/gibbs-$group-$start" \
        --start "$start" --end "$((start+4<end?start+4:end))" old=build/old strong=build/strong more=build/more \
        off=build/gibbs-0 gibbs=build/gibbs-1
    ) 7<"$lock"
done
