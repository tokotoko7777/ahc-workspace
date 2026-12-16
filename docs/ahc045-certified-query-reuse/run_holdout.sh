#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
test -s checkpoints/FREEZE.md && test -s checkpoints/FROZEN_READBACK.txt
sha256sum -c checkpoints/GATE.sha256
sha256sum -c checkpoints/BINARIES.sha256
export PYTHONHASHSEED=0
core=${1:-0}
for split in hold_nat hold_mid hold_dense hold_narrow; do
  test -s "dev/$split/manifest.json"
  taskset -c "$core" python3 tests/validate_reuse.py official/tester "dev/$split/in" "dev/$split/meta.csv" "results/$split.csv" \
    old=bin/incumbent stronger_single=bin/extend single_budget=bin/one_geo \
    candidate=bin/frozen shadow=bin/frozen_shadow tape=bin/frozen_tape --resume
done
set +e
python3 tests/project_gate_controls.py "$PWD" checkpoints/gate-projection
python3 tests/check_gate.py checkpoints/gate-projection --controls old stronger_single single_budget shadow > results/holdout-gate.json
rc=$?
set -e
if [[ "$rc" == 1 ]] && python3 -c 'import json; assert not json.load(open("results/holdout-gate.json"))["adopted"]';then
  echo 'Heldout rejected; authentic remains unopened' >&2
elif [[ "$rc" == 0 ]]; then
  python3 -c 'import json; assert json.load(open("results/holdout-gate.json"))["adopted"]'
  sha256sum results/holdout-gate.json results/hold_{nat,mid,dense,narrow}.csv > checkpoints/GATE.PASSED
else
  echo 'Invalid or unfinished heldout results' >&2; exit "$rc"
fi
cat results/holdout-gate.json
