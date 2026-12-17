#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
core=${1:-7}
sha256sum -c --quiet checkpoints/frozen.sha256
sha256sum -c --quiet checkpoints/holdout.sha256
mapfile -t controls <checkpoints/controls.txt
(
 flock -x 9
 date -Ins
 sha256sum -c --quiet checkpoints/frozen.sha256
 for p in hold_natural hold_small hold_medium hold_dense hold_large hold_giant;do
  taskset -c "$core" python3 tests/flow_run_v3.py gate "$p" "${controls[@]}" nominee --shadow >"logs/gate-$p.log"
 done
 taskset -c "$core" python3 tests/gate.py
 sha256sum results/gate-*.csv results/gate-result.json >checkpoints/PASSED
 sha256sum -c --quiet checkpoints/PASSED
 date -Ins
) 9>/workspace/shared/ahc-matched-benchmark.lock
