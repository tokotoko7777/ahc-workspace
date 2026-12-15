#!/usr/bin/env bash
set -euo pipefail
p="$(cd "$(dirname "$0")/.." && pwd)"
w="$(realpath "$1")";t="$(realpath "$2")"
until [[ -s "$w/formal-audit.log" && -s "$p/results/authentic/summary.json" ]]; do
    sleep 10
done
cxx="${CXX:-g++}"
get_times(){
   bash "$p/paired.sh" "$t/vis" "$w/$1" "$w/$2" "$3" "${@:4}"
}
get_times finaldev after-freeze-dev '0 1 2 3 4 5' incumbent="$w/frozen" redistrict="$w/redivide" reserved="$w/anchor" park="$w/park" detour="$w/park-detour" &
job_a=$!
get_times held2 extra-held '6 7 8' old="$w/old1450" extra="$w/remake1450" candidate="$w/frozen" &
job_b=$!
wait "$job_a";wait "$job_b"
get_times challenge twenty-grid '0 1 2 3' old="$w/old1450" candidate="$w/frozen" &
job_c=$!
"$cxx" -std=gnu++23 "$p/fixed_patch.cpp" -o "$w/fixed-exchange" 
taskset -c 4 python3 -B "$p/experiments/budget_curve.py" "$t" "$w/windows" "$w/pure" "$w/fixed-exchange" "$w/budget-curve.csv" --attempts 180 650 1800 5000 12000 &
job_d=$!
taskset -c 5 python3 -B "$p/experiments/resource_check.py" "$t/vis" "$w/frozen" "$w/challenge" "$w/peak.csv" &
job_e=$!
get_times construct rescue-forest '6 7 8' pure="$w/pure" old_ordered="$w/con4" cap="$w/con5" &
job_f=$!
wait "$job_c";wait "$job_d";wait "$job_e";wait "$job_f"
