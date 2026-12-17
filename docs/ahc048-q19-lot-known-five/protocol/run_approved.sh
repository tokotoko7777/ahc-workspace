#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 MKL_NUM_THREADS=1
[[ ${1:-unset} == approved-artificial2-then-known5 && $# == 1 ]]
[[ ! -e lock.log && ! -e measured ]]
sha256sum --strict -c REGISTERED_SHA256SUMS
exec 9>/workspace/shared/ahc-matched-benchmark.lock
flock -n -x 9 || { echo 'lock busy, not started'; exit 75; }
export Q19_FIXED_SCORING_AUTHORIZED=artificial2-then-known5
echo "acquired_jst=$(TZ=Asia/Tokyo date --iso-8601=ns)" | tee lock.log
trap 's=$?; flock -u 9; echo "released_jst=$(TZ=Asia/Tokyo date --iso-8601=ns) exit=$s" | tee -a lock.log; exit "$s"' EXIT
taskset -c 1 python3 -B src/run_known.py measured 2>&1 | tee scoring.log
