#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
lock=${AHC061_LOCK:-/workspace/scratch/8f8fad9a9fb7/ahc-research-recovery-20261217/benchmark.lock}
mkdir -p runs/frontier-probe-fixed
for i in {0..11}; do
 for src in guard pilot; do
 (
   flock -x 7
   f="runs/frontier-probe-fixed/$src-$i.csv.gz"
   if [[ ! -e "$f" ]]; then
     taskset -c "${AHC061_CPU:-6}" python3 -B scan_frontier_fixed.py "$src" "$i" | gzip -n > "$f.tmp"
     mv "$f.tmp" "$f"
   fi
 ) 7<"$lock"
 done
done
