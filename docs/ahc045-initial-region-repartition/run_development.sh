#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
# Concurrent cores are convenient for structural screening only.
# Every decision from timings must be rechecked serial on a single pinned core.
for i in $(seq 1 90); do
 if [[ -x bin/control && -x bin/region && -x bin/geom && -x bin/region_shadow && -x bin/hybrid ]];then break;fi
 sleep 2
done
test -x bin/control && test -x bin/region && test -x bin/geom && test -x bin/region_shadow && test -x bin/hybrid
arms=(old=bin/frozen old_more=bin/control region=bin/region geo=bin/geom region_shadow=bin/region_shadow hybrid=bin/hybrid)
for t in "0 dev_nat" "1 dev_sparse" "2 dev_mid" "3 dev_many";do
 read -r cpu split <<< "$t"
 taskset -c "$cpu" python3 tests/validate_reuse.py official/tester dev/"$split"/in dev/"$split"/meta.csv results/"$split".csv "${arms[@]}" --resume > results/"$split".log 2>&1 &
done
bad=0;for j in $(jobs -p);do wait "$j" || bad=1;done
cat results/dev_*.log
exit "$bad"
