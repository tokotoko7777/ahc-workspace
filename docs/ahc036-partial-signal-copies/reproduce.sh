#!/usr/bin/env bash
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1
root=$(cd "$(dirname "$0")" && pwd)
work=$(realpath -m "${1:?reproduce.sh WORK ASSETS [FORMAL_CPUS] [FRESH_CPU]}")
assets=$(realpath "${2:?Provide official tools.zip, unpacked/built tools, system-seeds.txt, input.csv, result.csv, results.json; see SOURCES.md}")
cpus=${3:-0}; fresh_cpu=${4:-$cpus}
if [[ "$fresh_cpu" == *,* ]]; then fresh_cpu=${fresh_cpu%%,*}; fi
mkdir -p "$work/fresh" "$work/official"
compile() { local out=$1; shift; g++ -std=c++23 "$@" -o "$work/$out"; }
cd "$root"
compile bare solver.cpp
compile selected -DAHC036_STATS solver.cpp
compile prior1450 -DAHC036_STATS frozen_frontier.cpp
compile long2350 -DAHC036_STATS -DAHC036_BUDGET_MS=2350 frozen_frontier.cpp
compile bit1450 -DAHC036_STATS -DAHC036_BIT_FRONTIER route_feedback.cpp
compile test_frontier -DAHC036_BIT_FRONTIER test_frontier.cpp
compile test_patch test_patch.cpp
compile coverage_usage coverage_usage.cpp
"$work/test_frontier"
"$work/test_patch"
"$work/coverage_usage"
python3 bench.py generate fresh --assets "$assets" --work "$work/fresh" --build "$work"
python3 bench.py run hold --assets "$assets" --work "$work/fresh" --build "$work" --cores "$fresh_cpu" --key hold1450 --arms prior1450 bit1450 selected
python3 bench.py run verify --assets "$assets" --work "$work/fresh" --build "$work" --cores "$fresh_cpu" --key bare --arms prior1450 bare long2350
if [[ "${RUN_HISTORICAL:-0}" == 1 ]]; then
 python3 bench.py generate official --assets "$assets" --work "$work/official" --build "$work"
 for arm in prior1450 selected; do
  python3 bench.py run official --assets "$assets" --work "$work/official" --build "$work" --cores "$cpus" --key "official-$arm" --arms "$arm"
 done
 python3 rank_common.py "$assets" "$work/official/official-prior1450.csv" "$work/official/official-selected.csv" "$work/formal"
fi
