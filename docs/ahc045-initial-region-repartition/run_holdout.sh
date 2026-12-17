#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
test -s checkpoints/FROZEN_READBACK.txt
sha256sum -c checkpoints/GATE.sha256
sha256sum -c checkpoints/BINARIES.sha256
sha256sum -c checkpoints/HOLDOUT_MANIFESTS.sha256
core=${1:-0};shift
controls=("$@")
arms=(old=bin/frozen old_more=bin/control candidate=bin/challenger shadow=bin/challenger_shadow)
refs=(old old_more shadow)
if [[ "${controls[*]}" == "with_hybrid" ]];then
   arms+=(current_hybrid=bin/current_hybrid)
   refs+=(current_hybrid)
fi
for split in hold_nat hold_sparse hold_mid hold_many hold_narrow;do
    taskset -c "$core" python3 tests/validate_reuse.py official/tester dev/"$split"/in dev/"$split"/meta.csv results/"$split".csv "${arms[@]}" --resume
done
set +e
python3 tests/check_gate.py "$PWD" --controls "${refs[@]}" > results/holdout-gate.json
ret=$?;set -e
if [[ "$ret" == 0 ]];then
   python3 -c 'import json; assert json.load(open("results/holdout-gate.json"))["adopted"]'
   sha256sum results/holdout-gate.json results/hold_{nat,sparse,mid,many,narrow}.csv > checkpoints/GATE.PASSED
elif [[ "$ret" == 1 ]];then
   python3 -c 'import json; assert not json.load(open("results/holdout-gate.json"))["adopted"]'
   printf 'Rejected; original 3,000 remain unopened\n' >&2
else
   exit "$ret"
fi
cat results/holdout-gate.json
