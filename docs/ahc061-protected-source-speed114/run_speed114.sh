#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
L=$(realpath ../ahc-research-recovery-20261217/benchmark.lock)
first=${1:-0};last=${2:-11};seed=${3:-197512143}
for ((i=first;i<=last;++i)); do
 for g in natural forced; do
  (
   flock -x 7
   [[ ! -e runs/.pause_speed114 ]] || exit 44
   (($(date +%s) < $(date -d "2026-12-18T17:55:00+09:00" +%s)-10)) || exit 44
   a=(old=build/speed114-0,6,44,10,8,1700,"$seed" cache=build/speed114-1,6,44,10,8,1700,"$seed"
      select=build/speed114-2,6,44,10,8,1700,"$seed" both=build/speed114-3,6,44,10,8,1700,"$seed")
   shift=0; [[ $g == natural ]] || shift=1; rot=$(((i+shift)%4))
   f=(); ((i%2==0)) || f=(--reverse)
   taskset -c 6 python3 -B tools/bench_speed114.py official/target/release/tester "historical/opening100-$g" "runs/speed114-$seed-$g-$i" \
    --start "$i" --end "$((i+1))" --reps 2 ${f[@]} ${a[@]:rot} ${a[@]:0:rot}
  ) 7<"$L"
 done
done
