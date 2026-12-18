#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
lock=/workspace/scratch/8f8fad9a9fb7/ahc-research-recovery-20261217/benchmark.lock
test "$(stat -Lc '%d:%i' "$lock")" = 65040:1222241
gen=official/target/release/gen
test -x "$gen"
for k in 0 4 8; do
 for rep in 0 1 2; do
 (
  flock -x 7
  x=(); ((rep%2==0)) || x=(--reverse)
  taskset -c 6 python3 -B tools/bench.py official/target/release/tester historical/guard "runs/merge-fixed-$k-r$rep" \
     --start "$k" --end "$((k+4))" "${x[@]}" off=build/merge-root-off,6,44,7,8,1700 on=build/merge-root-on,6,44,7,8,1700
 ) 7<"$lock"
 done
done
