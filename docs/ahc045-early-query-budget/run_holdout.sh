#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
sha256sum -c checkpoints/frozen.sha256
sha256sum -c checkpoints/holdout.sha256
core=${1:-7}
for p in hold_natural hold_sparse hold_low hold_middle hold_dense hold_long;do
 taskset -c "$core" python3 tests/run_matched.py "$p" gate old_audit fast speed nominee match full --match nominee match
done
python3 tests/gate.py
sha256sum results/gate-*.csv results/gate-result.json >checkpoints/GATE.PASSED
sha256sum -c checkpoints/GATE.PASSED
