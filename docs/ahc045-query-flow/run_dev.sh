#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
batch=${1:-q1};shift
if [[ "$batch" == q1 ]];then
 splits=(b_nat b_small b_pack b_dense b_giant)
 arms=(base split far near free_tail reserved_tail borrow_tail holdback combined)
else
 splits=(v2_nat v2_thin v2_dense v2_big v2_near)
 arms=("$@");shift "$#"
fi
jobs=()
for i in "${!splits[@]}"; do
 s=${splits[$i]}
 taskset -c "$i" python3 tests/flow_run.py "$batch" "$s" "${arms[@]}" --shadow >"logs/$batch-$s.log" 2>&1 & jobs+=("$!")
done
rc=0;for j in "${jobs[@]}";do wait "$j"||rc=1;done
wc -l results/"$batch"-*.csv
exit "$rc"
