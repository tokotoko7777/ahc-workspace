#!/usr/bin/env bash
set -euo pipefail
if [[ $# -lt 3 ]]; then echo "Usage: $0 path/to/gen path/to/vis new-work [cpu]" >&2; exit 2; fi
GEN=$(realpath "$1"); VIS=$(realpath "$2")
mkdir -p "$3"; WORK=$(realpath "$3"); CPU=7
if [[ $# -ge 4 ]]; then CPU=$4; fi
cd -- "$(dirname "$0")"
export PYTHONDONTWRITEBYTECODE=1
for f in prior fast_prior route_control fixed_lookahead final_solver; do
  g++ -std=c++23 "$f.cpp" -o "$WORK/$f"
  if [[ "$f" != prior ]]; then g++ -std=c++23 -DAHC056_TRACE=1 "$f.cpp" -o "$WORK/$f-trace"; fi
done
g++ -std=c++23 -DAHC056_MODE=2 -DAHC056_TRACE=1 final_solver.cpp -o "$WORK/closure-trace"
g++ -std=c++23 -DAHC056_MODE=1 -DAHC056_TRACE=1 final_solver.cpp -o "$WORK/strict-trace"
g++ -std=c++23 -DAHC056_MODE=3 -DAHC056_TRACE=1 final_solver.cpp -o "$WORK/hybrid-trace"
g++ -std=c++23 differential.cpp -o "$WORK/diff"
g++ -std=c++23 compiler_equivalence.cpp -o "$WORK/compiler-equivalence"
taskset -c "$CPU" "$WORK/diff"
python3 make_study.py | cmp - final_solver.cpp
python3 make_study.py --fast-prior | cmp - fast_prior.cpp
python3 make_study.py --ties | cmp - route_control.cpp
python3 make_study.py --fixed | cmp - fixed_lookahead.cpp
bench(){
  local split=$1 run=$2; shift 2
  taskset -c "$CPU" python3 bench.py "$GEN" "$VIS" "$WORK/$run" "$WORK/$run.csv" "$split" "$@"
}
bench dev dev-closure prior:"$WORK/prior" routes:"$WORK/route_control-trace" strict:"$WORK/strict-trace" closure:"$WORK/closure-trace" hybrid:"$WORK/hybrid-trace"
bench dev dev-final prior:"$WORK/prior" routes:"$WORK/route_control-trace" lookahead:"$WORK/fixed_lookahead-trace" predictive_ties:"$WORK/final_solver-trace"
bench primary primary prior:"$WORK/prior" fast:"$WORK/fast_prior-trace" routes:"$WORK/route_control-trace" closure:"$WORK/closure-trace" lookahead:"$WORK/fixed_lookahead-trace" predictive_ties:"$WORK/final_solver-trace"
bench bare bare prior:"$WORK/prior" fast:"$WORK/fast_prior" routes:"$WORK/route_control" fixed:"$WORK/fixed_lookahead" new:"$WORK/final_solver"
taskset -c "$CPU" "$WORK/compiler-equivalence" "$WORK"/dev-final/inputs/*.txt
if printenv AHC056_AUDIT_DIR >/dev/null; then
  O=$(realpath "$AHC056_AUDIT_DIR")
  taskset -c "$CPU" python3 audit.py "$GEN" "$VIS" "$O/official-seeds.txt" "$O/official-inputs.csv" \
    "$O/official-scores.csv" "$O/official-ranks.json" "$WORK/official" \
    --arm "baseline:$WORK/fast_prior:$PWD/fast_prior.cpp" --arm "predictive:$WORK/final_solver:$PWD/final_solver.cpp"
fi
