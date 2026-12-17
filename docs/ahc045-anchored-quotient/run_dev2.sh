#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
(
  sha256sum -c checkpoints/d2-source.sha256
  flock -sn 9 || exit 42
  date -Iseconds
  taskset -c "${AHC_CPU:-7}" python3 tests/run.py d2 d2_natural incumbent receipt mix mix_shadow --low 8 --upto 12 --shadow
  for s in l3 l4 l5 l6 l7;do
    taskset -c "${AHC_CPU:-7}" python3 tests/run.py d2 "d2_$s" incumbent receipt mix mix_shadow --upto 3 --shadow
  done
  date -Iseconds
) 9>"${AHC_LOCK:-/workspace/shared/ahc-matched-benchmark.lock}" >logs/d2.log 2>&1
