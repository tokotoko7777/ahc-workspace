#!/usr/bin/env bash
set -euo pipefail
if (( $#<4 ));then
 echo 'use: reproduce.sh OFFICIAL_BIN OFFICIAL_SEEDS WORK {kernel|graph-fixed|mask-fixed|construct-fixed|trace|dev1|dev2|dev3|dev4|dev5|held} [CPU]' >&2;exit 2
fi
o="$(realpath "$1")";seed="$(realpath "$2")";mkdir -p "$3"
work="$(realpath "$3")"; mode="$4";cpu="${5:-3}"
cd "$(dirname "$0")";mkdir -p "$work"/{bin,results}
build(){
 local n="$1" f
 case "$n" in
 incumbent|longtail) f="parents/$n.cpp";;
 index) f=parents/candidate.cpp;;
 candidate) f=frozen_candidate.cpp;;
 graph-uninstrumented-fixed) f=parents/graph_regraft_fixed.cpp;;
 *) f="source/$n.cpp";;
 esac
 g++ -std=gnu++23 "$f" -o "$work/bin/$n"
}
cohort(){
 local n="$1"
 python3 -B cohorts.py "$o/gen" "$seed" "$work" "$n"
 if [[ -f "manifests/$n.json" ]];then cmp "manifests/$n.json" "$work/$n/manifest.json";fi
}
run(){
 local c="$1" dst="$2" test="$3";shift 3
 local -a ar=()
 for q in "$@";do
  local a="${q%:*}" f="${q#*:}"
  build "$f";ar+=("$a=$work/bin/$f")
 done
 python3 -B bench.py "$o/vis" "$work/$c" "$work/results/$dst.csv" "${ar[@]}" --cpu "$cpu" --scoring "$test" --save "$work/results/$dst-outputs" --resume
}
case "$mode" in
 kernel)
   for t in reverse_planting harvest_cut_bound reverse_harvest_masks phase_boundary_stream;do
     g++ -std=gnu++23 "tests/$t.cpp" -o "$work/bin/unit-$t"
     taskset -c "$cpu" "$work/bin/unit-$t"
   done
   cp source/inventory-0.cpp "$work/inventory-generated.cpp"
   g++ -std=gnu++23 -I "$work" tests/inventory_matching.cpp -o "$work/bin/test-inventory"
   taskset -c "$cpu" "$work/bin/test-inventory"
   ;;
 graph-fixed)
   cohort fixed;run fixed graph-fixed fixed exact:graph-uninstrumented-fixed instrumented:graph-mode3-fixed shadow:graph-shadow-fixed lazy:graph-lazy-fixed
   ;;
 mask-fixed)
   cohort fixed;run fixed mask-fixed fixed four:graph-mode2-lazy-fixed shadow:mask-shadow-fixed backward:mask-back-fixed
   ;;
 construct-fixed)
   cohort fixed;run fixed construct-fixed fixed old:construct-old rev0:construct-rev-0 rev1:construct-rev-1 rev2:construct-rev-2
   ;;
 trace)
   cohort trace;run trace trace-base timed longtail:longtail index:index
   build reverse-trace;build reverse-cut-trace
   python3 -B reverse_trace.py "$work/trace" "$work/results/trace-base-outputs" "$work/results/reverse-trace.csv" "raw=$work/bin/reverse-trace" "cut=$work/bin/reverse-cut-trace" --cpu "$cpu"
   python3 -B inventory_trace.py "$work/trace" "$work/results/trace-base-outputs" "$o/vis" "$work/results/inventory-trace.csv" "$work/results/inventory-trace-outputs"
   ;;
 dev1)
   cohort dev1;run dev1 dev1 timed incumbent:incumbent longtail:longtail index:index graph_only:graph-mode1 graph_fill:graph-mode2 graph_regraft:graph-mode3 lazy:graph-lazy fixed_dates:reverse-1 reverse:reverse-2
   ;;
 dev2)
   cohort dev2;run dev2 dev2 timed incumbent:incumbent longtail:longtail index:index graph_only:graph-mode1 graph_fill:graph-mode2 graph_regraft:graph-mode3 lazy:graph-lazy fixed_cut:reverse-cut-1 reverse_cut:reverse-cut-2 reverse_parent:construct-rev-mix
   ;;
 dev3)
   cohort dev3;run dev3 dev3 timed incumbent:incumbent longtail:longtail index:index graph_only:graph-mode1 graph_fill:graph-mode2 graph_regraft:graph-mode3 lazy:graph-lazy exact_inventory:inventory-0 fixed_calendar:inventory-1 reverse_calendar:inventory-2 reverse_gain_order:inventory-3
   ;;
 dev4|dev5)
   cohort "$mode";run "$mode" "$mode" timed incumbent:incumbent longtail:longtail index:index graph_fill:graph-mode2 graph_regraft:graph-mode3 cycle_forward:graph-cycle-2 backward_strict:backward-strict-v2 backward_regraft:backward-regraft-v2 backward_cycle:backward-cycle-v2 exact_inventory:inventory-0 reverse_calendar:inventory-2
   ;;
 held)
   python3 -B - <<'PY'
import hashlib,json
from pathlib import Path
d=json.loads(Path("FREEZE.json").read_text())
assert hashlib.sha256(Path("frozen_candidate.cpp").read_bytes()).hexdigest()==d['source_sha']
PY
   refs=($(python3 -c 'import json;print(" ".join(json.load(open("FREEZE.json"))["refs"]))'))
   parts=(candidate:candidate)
   for r in "${refs[@]}";do
     case "$r" in graph_fill) f=graph-mode2;;graph_regraft) f=graph-mode3;;lazy) f=graph-lazy;;*) f="$r";;esac
     parts+=("$r:$f")
   done
   for n in holdout stress;do cohort "$n";run "$n" "$n" timed "${parts[@]}";done
   python3 -B gate.py "$work/results" candidate "${refs[@]}" >"$work/results/GATE_RESULT.json"
   ;;
 *) exit 2;;
esac
