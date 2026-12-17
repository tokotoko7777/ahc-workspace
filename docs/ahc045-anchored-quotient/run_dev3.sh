#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
(
 sha256sum -c checkpoints/d3-source.sha256
 flock -sn 9 || exit 42
 date -Iseconds
 taskset -c "${AHC_CPU:-7}" python3 tests/run_deferred.py d3 d3_natural incumbent deferred_control deferred --upto 12 --scope-deferred --shadow
 for s in l4a l4b l5 l6 l7;do
   taskset -c "${AHC_CPU:-7}" python3 tests/run_deferred.py d3 "d3_$s" incumbent deferred_control deferred --upto 1 --shadow
 done
 date -Iseconds
) 9>"${AHC_LOCK:-/workspace/shared/ahc-matched-benchmark.lock}" >logs/d3.log 2>&1
