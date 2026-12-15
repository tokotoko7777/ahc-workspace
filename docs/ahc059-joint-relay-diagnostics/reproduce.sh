#!/usr/bin/env bash
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1
root=$(cd "$(dirname "$0")" && pwd)
tool=$(realpath "${1:?reproduce.sh OFFICIAL_TOOLS WORK [CPU or comma-separated CPUs]}")
work=$(realpath -m "${2:?Specify a fresh work directory}")
cpus=${3:-0}
first=${cpus%%,*}
mkdir -p "$work"
cd "$root"
build(){ local n=$1; shift; g++ -std=c++23 "$@" -o "$work/$n"; }
build prior -DSTUDY incumbent.cpp
build quiet solver.cpp
build quiet_rescue candidate_rescue.cpp
build incumbent_more -DSTUDY incumbent_more.cpp
for k in candidate_rotation candidate_slack candidate_reversible candidate_rescue candidate_rescue_slack; do build "$k" -DSTUDY "$k.cpp"; done
build diff_latest differential.cpp
build post post_only.cpp
python3 bench.py generate --tools "$tool" --work "$work" --build "$work"
parallel(){ python3 parallel.py --tools "$tool" --work "$work" --build "$work" --cores "$cpus" "$@"; }
export AHC059_CPU=$first
"$work/diff_latest" 3 < "$tool/in/0000.txt"
python3 diagnose_fixed.py "$tool" "$work" "$work/diff_latest" "$work/fixed.csv"
parallel --cohort holdout --key hold --count 40 --arms old1720 oldboost frozen_rotation frozen_slack frozen_reversible
parallel --cohort standalone --key standalone --count 10 --arms quiet old1720 old1880 quiet_rescue
if [[ "${AHC059_SAMPLE150:-0}" == "1" ]]; then
 parallel --cohort sample150 --key sample150 --count 150 --arms old1720 oldboost frozen_rescue frozen_rescue_slack
fi
