#!/usr/bin/env bash
set -euo pipefail
if (( $# < 4 ));then
  echo 'usage: reproduce.sh OFFICIAL_BIN_DIR SYSTEM_SEEDS WORK {kernel|trace|fixed|dev1|dev2|dev3|dev4|aisle|dev5|held} [CPU]' >&2;exit 2
fi
o="$(cd "$1"&&pwd)";seed="$(realpath "$2")";mkdir -p "$3"
work="$(cd "$3"&&pwd)"
mode=$4;cpu=${5:-3}
cd "$(dirname "$0")"
mkdir -p "$work"/{source,bin,results}
build(){
  local name=$1;local f
  if [[ "$name" == candidate ]];then f=candidate.cpp
  elif [[ -f "source/$name.cpp" ]];then f="source/$name.cpp"
  else
    local recipe
    recipe=$(awk -F '\t' -v n="$name" '$1==n{print $2;exit}' BUILDS.tsv)
    [[ -n "$recipe" ]]
    if [[ "$recipe" = base-* ]];then
      f="${recipe#base-}.cpp"
    else
      local -a args
      read -r -a args <<< "$recipe"
      f="$work/source/$name.cpp"
      python3 -B build.py "$f" "${args[@]}"
    fi
  fi
  g++ -std=gnu++23 "$f" -o "$work/bin/$name"
}
cohort(){
  local n=$1
  if [[ "$n" = aisledev ]];then
    python3 -B aisle_cohort.py "$o/gen" "$seed" "$work"
  else
    python3 -B cohorts.py "$o/gen" "$seed" "$work" "$n"
  fi
  if [[ -f "manifests/$n.json" ]]; then cmp "manifests/$n.json" "$work/$n/manifest.json";fi
}
bench(){
  local cohort=$1 dst=$2 scoring=$3
  shift 3
  local s arm f
  local -a execs=()
  for s in "$@";do
    arm="${s%%:*}";f="${s#*:}"
    build "$f";execs+=("$arm=$work/bin/$f")
  done
  python3 -B bench.py "$o/vis" "$work/$cohort" "$work/results/$dst.csv" "${execs[@]}" --cpu "$cpu" --scoring "$scoring" --save "$work/results/$dst-outputs" --resume
}
case "$mode" in
 kernel)
  python3 -B build.py "$work/source/generated-gate.cpp" --gate-beam 3
  for k in two_gate harvest_subset stagger end_assignment phase_boundary gate_window;do
    g++ -std=gnu++23 -I "$work/source" "test_$k.cpp" -o "$work/bin/test_$k"
    taskset -c "$cpu" "$work/bin/test_$k"
  done
  g++ -std=gnu++23 research_next/test_deadline_inventory.cpp -o "$work/bin/test_deadline_inventory"
  taskset -c "$cpu" "$work/bin/test_deadline_inventory"
  for e in examples/*.cpp;do
    g++ -std=gnu++23 "$e" -o "$work/bin/example"
    taskset -c "$cpu" "$work/bin/example"
  done
  ;;
 trace)
  cohort trace
  bench trace trace-base timed incumbent:incumbent longtail:longtail deadw:deadw
  for arm in trace_index_initial trace_index;do
    g++ -std=gnu++23 "$arm.cpp" -o "$work/bin/$arm"
    python3 -B trace_index.py "$work/trace" "$work/results/trace-base-outputs" "$work/bin/$arm" "$o/vis" \
      "$work/results/$arm.csv" "$work/results/$arm-outputs" --cpu "$cpu"
  done
  ;;
 fixed)
  cohort fixed
  bench fixed batch-fixed fixed old:control_fixed dp:batch_fixed simple:greedy_fixed sequential:sequential_fixed
  bench fixed fixed-counterfactual fixed plain:batch_fixed bound:batch_bound_fixed counter:batch_cmp_fixed stagger:stagger_fixed stagger_dual:stagger_mix_fixed young:young_fixed
  bench fixed fixed-reverse-and-speed fixed old:speed_old_fix indexed:speed_fix reverse:end_fixed gate:gatefixed gate_control:gate_fixed_loops
  bench fixed fixed-island-graph fixed speedy:speed_fix island:island_fixed graph:graph_batch_fixed
  ;;
 dev1)
  cohort dev1
  bench dev1 dev1-sync timed incumbent:incumbent longtail:longtail deadw:deadw prior_index:prior_index batch:batch greedy:greedy sequential:sequential island:batch_island
  ;;
 dev2)
  cohort dev2
  bench dev2 dev2-stagger timed prior_index:prior_index deadw:deadw longtail:longtail stagger:stagger stagger_mix:stagger_mix young:young young_stagger:young_stagger counter:batch_cmp stagger_counter:stag_cmp
  ;;
 dev3)
  cohort dev3
  bench dev3 dev3-construction timed longtail:longtail deadw:deadw speed:speed stagger_prior:young_stagger stagger_long:young_stag_long sequential:young_seq_long adaptive:young_stag_adapt gate_first:early_gate_plus gate_control:early_gate_control common_end:end_young
  ;;
 dev4)
  cohort dev4
  bench dev4 dev4-gated timed longtail:longtail deadw:deadw speed:speed island:island_young island_seq:island_seq graph_young:graph_batch_young graph_tail:graph_batch follow:young_follow_long
  ;;
 aisle)
  cohort aisledev
  bench aisledev aisle-isolation timed speed:speed island:island_young island_seq:island_seq adaptive:island_adapt
  ;;
 dev5)
  cohort dev5
  bench dev5 dev5-confirm timed longtail:longtail deadw:deadw speed:speed sequential:young_seq_long island_seq:island_seq island_stagger:island_young graph_regraft:graph_regraft
  ;;
 held)
  test -f FREEZE.json
  python3 - <<'PY'
import hashlib,json
from pathlib import Path
f=json.load(open("FREEZE.json"))
assert hashlib.sha256(Path("candidate.cpp").read_bytes()).hexdigest()==f["source_sha"]
PY
  refs=$(python3 -c 'import json; print(" ".join(json.load(open("FREEZE.json"))["refs"]))')
  parts=()
  for r in $refs;do parts+=("$r:$r");done
  for m in holdout stress;do cohort "$m";bench "$m" "$m" timed candidate:candidate "${parts[@]}";done
  python3 -B gate.py "$work/results" candidate $refs > "$work/results/GATE_RESULT.json"
  ;;
 *) exit 2;;
esac
