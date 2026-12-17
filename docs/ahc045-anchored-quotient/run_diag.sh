#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
(
  flock -sn 9 || exit 42
  date -Iseconds
  for s in l3 l4 l5 l6 mid lowm;do
   taskset -c "${AHC_CPU:-7}" python3 tests/run.py d1r "d1_$s" diagnose --upto 2
  done
  taskset -c "${AHC_CPU:-7}" python3 tests/run.py d1r d1_natural diagnose --low 6 --upto 16
  date -Iseconds
) 9>"${AHC_LOCK:-/workspace/shared/ahc-matched-benchmark.lock}" >logs/d1r.log 2>&1
