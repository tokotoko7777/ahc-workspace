#!/usr/bin/env bash
set -euo pipefail
if [[ $# -lt 3 ]]; then echo "Usage: $0 path/to/gen path/to/vis new-work [cpu]" >&2; exit 2; fi
GEN=$(realpath "$1"); VIS=$(realpath "$2")
mkdir -p "$3"; WORK=$(realpath "$3"); CPU=7
if [[ $# -ge 4 ]]; then CPU=$4; fi
cd -- "$(dirname "$0")"
export PYTHONDONTWRITEBYTECODE=1
g++ -std=c++23 prior.cpp -o "$WORK/prior"
g++ -std=c++23 final_solver.cpp -o "$WORK/frozen"
g++ -std=c++23 time_control.cpp -o "$WORK/time-control"
g++ -std=c++23 replay.cpp -o "$WORK/replay"
g++ -std=c++23 differential.cpp -o "$WORK/diff"
for arm in 0 1 2 3 4; do
  g++ -std=c++23 -DAHC057_ARM="$arm" -DAHC057_TRACE=1 final_solver.cpp -o "$WORK/arm$arm"
done
g++ -std=c++23 -DAHC057_ARM=1 -DAHC057_BLOCKS=0 -DAHC057_TRACE=1 final_solver.cpp -o "$WORK/coords"
taskset -c "$CPU" "$WORK/diff"
python3 make_study.py | cmp - final_solver.cpp
python3 make_study.py --perturb | cmp - time_control.cpp
bench() {
  local split=$1; shift
  taskset -c "$CPU" python3 bench.py "$GEN" "$VIS" "$WORK/replay" "$WORK/$split" "$WORK/$split.csv" "$split" "$@"
}
bench dev prior:"$WORK/prior" matched:"$WORK/arm0" coords:"$WORK/coords" retime:"$WORK/arm1" integrated:"$WORK/arm2" perturb:"$WORK/arm3" rotate:"$WORK/arm4"
bench primary prior:"$WORK/prior" matched:"$WORK/arm0" retime:"$WORK/arm1" perturb:"$WORK/arm3" rotate:"$WORK/arm4"
bench bare prior:"$WORK/prior" matched:"$WORK/arm0" perturb:"$WORK/time-control" frozen:"$WORK/frozen"
if printenv AHC057_SAMPLE_SEEDS >/dev/null; then
  bench sample prior:"$WORK/prior" frozen:"$WORK/frozen" --seed-list "$AHC057_SAMPLE_SEEDS" --limit 50
fi
