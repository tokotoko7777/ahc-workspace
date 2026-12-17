#!/usr/bin/env bash
set -euo pipefail
# Prepared for use only after the independent wide gate and explicit parent approval.
test "${1:-}" = approved-after-wide-parent
test ! -e run/k5-formal-verified && test ! -e run/k5-formal-solo && test ! -e run/k5-formal-2000
python3 -c 'import json;assert json.load(open("run/k5-widegate/summary.json"))["wide_gate_pass"]'
exec flock -n -x /workspace/shared/ahc-matched-benchmark.lock bash -c '
  set -euo pipefail
  sha256sum -c stage/k5-formal-approved-frozen.sha256
  date -Iseconds | tee run/k5-formal-lock-start.txt
  python3 -u stage/k5_formal_audit_prepared.py run/render-formal run/k4-dual-formal-2000 run/k5-formal-verified --approved-only
  date -Iseconds | tee run/k5-formal-solo-start.txt
  taskset -c 6 python3 -u stage/k5_formal_run_prepared.py solo run/k5-formal-probe-plan/solo.csv run/k5-formal-solo --approved-only
  date -Iseconds | tee run/k5-formal-batch-start.txt
  python3 -u stage/k5_formal_run_prepared.py batch run/k5-formal-verified/baseline111.csv run/k5-formal-2000 --approved-only
  date -Iseconds | tee run/k5-formal-batch-end.txt
  python3 -u stage/k5_formal_audit_prepared.py run/render-formal run/k4-dual-formal-2000 run/k5-formal-verified --batch run/k5-formal-2000 --approved-only
  date -Iseconds | tee run/k5-formal-lock-end.txt
'
