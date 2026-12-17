#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
[[ ${1:-blank} == meta10-roots-before-predict-before-truth && $# == 1 ]]
[[ ! -e lock.log && ! -e measured ]]
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 MKL_NUM_THREADS=1
sha256sum --strict -c REGISTERED_SHA256SUMS
exec 9>/workspace/shared/ahc-matched-benchmark.lock
flock -n -x 9 || { echo 'shared lock busy; no generation or scoring performed'; exit 75; }
export AHC017_ROOT_STUDY_APPROVED_NATURAL=reserved-root-study
echo "acquired_jst=$(TZ=Asia/Tokyo date --iso-8601=ns)" | tee lock.log
trap 's=$?; flock -u 9; echo "released_jst=$(TZ=Asia/Tokyo date --iso-8601=ns) exit=$s" | tee -a lock.log; exit "$s"' EXIT
taskset -c 8 timeout --kill-after=2s 345s python3 -B src/run_natural.py measured 2>&1 | tee run.log
