#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
main=(base far recut recut_hold triple focusall)
dev=(focusall focusshadow focuscount)
(
 flock -s 9
 if [[ "${SKIP_BUILD:-0}" != 1 ]];then
  taskset -c 7 bash compile.sh recut recut_hold triple focusall focusshadow focuscount >logs/build-q3.log 2>&1
  taskset -c 7 g++ -std=gnu++23 tests/test_three.cpp -o bin/test_three
  taskset -c 7 bin/test_three >results/test-three.txt
 fi
 # Simultaneous Q and legality smoke. No experiments are started on another
 # CPU under this lock. First 18 natural examples, no test-set selection.
 for z in 'v3_nat 18' 'v3_thin 7' 'v3_balanced 7' 'v3_pack 7'; do
   read -r s n <<<"$z"
   taskset -c 7 python3 tests/flow_run_v3.py q3 "$s" "${main[@]}" --shadow --limit "$n" >"logs/q3-$s.log" 2>&1
 done
 # Fresh part of the development cohort not used in q3.
 taskset -c 7 python3 tests/flow_run_v3.py exposure v3_nat "${dev[@]}" --count-to "${dev[@]}" --only 18 19 20 21 22 23 >logs/exposure-v3_nat.log 2>&1
 taskset -c 7 python3 tests/flow_run_v3.py exposure v3_thin "${dev[@]}" --count-to "${dev[@]}" --only 7 8 9 10 11 >logs/exposure-v3_thin.log 2>&1
) 9>/workspace/shared/ahc-matched-benchmark.lock
