#!/usr/bin/env bash
set -euo pipefail
base="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd -- "$base"
export PYTHONDONTWRITEBYTECODE=1 OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
mode="${1:-small}"
python src/test_phase.py
python src/test_fft.py
if [[ "$mode" == small ]]; then exit 0; fi
if [[ "$mode" != full || $# != 5 ]]; then
    echo 'usage: reproduce.sh [small | full OFFICIAL_TOOLS_ROOT OUTPUT_DIR CPU_NR LOCK_FILE]' >&2
    exit 2
fi
tooldir="$(realpath -- "$2")"
dest="$(realpath -m -- "$3")"
cpu="$4"; lock="$(realpath -m -- "$5")"
mkdir -p -- "$dest"
g++ -std=gnu++23 src/prefix.cpp -o "$dest/prefix"
python src/regenerate.py evidence/cases.csv "$tooldir/target/release/gen" "$dest/cohort"
taskset -c "$cpu" python src/phase.py "$dest/cohort" "$dest/plans"
python src/check_plans.py evidence/plans "$dest/plans"
# This is fixed-work research, not a time-gated contest benchmark. Serialization
# protects unrelated matched-time experiments running on the same machine.
flock -x "$lock" taskset -c "$cpu" python src/evaluate_fft.py "$dest/cohort" "$dest/plans" "$dest/eval" "$dest/prefix" "$tooldir/target/release/tester"
python src/compare_backend.py evidence/direct_partial.jsonl "$dest/eval/detail.jsonl"
python src/report.py "$dest/eval/detail.jsonl" "$dest/report"
