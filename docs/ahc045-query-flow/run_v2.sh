#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
batch=$1;shift
r=0
if [[ $batch == q2 ]];then
 groups=("v2_nat v2_thin" "v2_dense v2_big" "v2_near")
else
 groups=("v3_nat v3_thin" "v3_balanced" "v3_pack")
fi
for i in "${!groups[@]}";do
 (for s in ${groups[$i]};do taskset -c "$i" python3 tests/flow_run_v2.py "$batch" "$s" "$@" --shadow >"logs/$batch-$s.log" 2>&1;done) & j+=("$!")
done
for p in "${j[@]}";do wait "$p"||r=1;done
wc -l results/"$batch"-*.csv
exit "$r"
