#!/usr/bin/env bash
# Reproduction: by default a single pinned CPU. Do not overlap new timing runs.
set -euo pipefail
cd "$(dirname "$0")"
trial=${1:?select diag, v1, v2, v3, v4, v5};core=${2:-0}
runner=run_cases; options=()
case $trial in
diag) splits=(diag_nat diag_mid diag_dense diag_short diag_wide); arms=(old=bin/incumbent);;
v1) splits=(diag_nat diag_mid diag_dense diag_short diag_wide); arms=(old_audit fast shadow wave witness); options=(--qualifying --strict-pair fast shadow);;
v2) splits=(d2_nat d2_wide d2_dense d2_short d2_center d2_sparse); arms=(old_audit fast speed twice broad broad_shadow);;
v3) splits=(d3_nat d3_sparse d3_border d3_short d3_big); arms=(old_audit speed scope diverse reserve fused full);;
v4) splits=(p4_mid p4_many p4_dense); arms=(fused reask reask_nop);;
v5) splits=(d5_nat d5_low d5_border d5_very); arms=(old_audit speed full nominee match);runner=run_matched;options=(--match nominee match);;
*) exit 3;;
esac
mkdir -p logs results
for s in "${splits[@]}";do
 if [[ $trial == diag ]];then
   taskset -c "$core" python3 tests/validate_reuse.py official/tester "dev/$s/in" "dev/$s/meta.csv" "results/$s.csv" "${arms[@]}" --resume
 else
   taskset -c "$core" python3 "tests/$runner.py" "$s" "$trial" "${arms[@]}" "${options[@]}" >"logs/$trial-$s.log"
 fi
done
