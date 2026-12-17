#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
batch=$1;shift
if [[ $batch == q2r ]];then
 rows=("v2_nat 16" "v2_thin 7" "v2_dense 6" "v2_near 6" "v2_big 6")
else
 rows=("v3_nat 20" "v3_thin 12" "v3_balanced 10" "v3_pack 10")
fi
for row in "${rows[@]}";do
 read -r split n <<<"$row"
 taskset -c 7 python3 tests/flow_run_v2.py "$batch" "$split" "$@" --shadow --limit "$n" >"logs/$batch-$split.log" 2>&1
done
wc -l results/"$batch"-*.csv
