#!/usr/bin/env bash
set -euo pipefail
if [[ $# -lt 3 ]]; then
  echo "Usage: $0 path/to/gen path/to/tester path/to/new-work [cpu]" >&2; exit 2
fi
GEN=$(realpath "$1"); TESTER=$(realpath "$2")
mkdir -p "$3"; WORK=$(realpath "$3"); CPU=7
if [[ $# -ge 4 ]]; then CPU=$4; fi
cd -- "$(dirname "$0")"
export PYTHONDONTWRITEBYTECODE=1
# Pragma is in the sources; no extra optimization flags.
g++ -std=c++23 prior.cpp -o "$WORK/prior"
g++ -std=c++23 final_solver.cpp -o "$WORK/frozen"
g++ -std=c++23 -DAHC054_MODE=6 final_solver.cpp -o "$WORK/matched"
g++ -std=c++23 -DAHC054_TRACE=1 final_solver.cpp -o "$WORK/long-trace"
g++ -std=c++23 -DAHC054_TRACE=1 -DAHC054_MODE=6 final_solver.cpp -o "$WORK/matched-trace"
for arm in 0 1 2 3 4; do
  g++ -std=c++23 -DAHC054_TRACE=1 -DAHC054_MODE="$arm" final_solver.cpp -o "$WORK/arm$arm"
done
for target in replay test_fast test_fictional test_posterior; do
  g++ -std=c++23 "$target.cpp" -o "$WORK/$target"
done
python3 make_study.py > "$WORK/rebuilt.cpp"
cmp "$WORK/rebuilt.cpp" final_solver.cpp
taskset -c "$CPU" "$WORK/test_posterior" | tee "$WORK/posterior-oracle.log"
bench() {
  local split=$1; shift
  taskset -c "$CPU" python3 bench.py "$GEN" "$TESTER" "$WORK/replay" \
    "$WORK/$split" "$WORK/$split.csv" "$split" "$@"
}
bench dev prior:"$WORK/prior" long:"$WORK/long-trace" matched:"$WORK/matched-trace"
bench primary prior:"$WORK/prior" lazy:"$WORK/arm0" long:"$WORK/long-trace" matched:"$WORK/matched-trace" live_post:"$WORK/arm3" live_flat:"$WORK/arm4"
bench bare prior:"$WORK/prior" long:"$WORK/frozen" matched:"$WORK/matched"
taskset -c "$CPU" "$WORK/test_fast" "$WORK"/dev/inputs/*.txt > "$WORK/fixed-spines.csv"
taskset -c "$CPU" "$WORK/test_fictional" "$WORK"/dev/inputs/*.txt > "$WORK/fixed-simulations.csv"
if printenv AHC054_AUDIT_DIR >/dev/null; then
  DIR=$(realpath "$AHC054_AUDIT_DIR")
  taskset -c "$CPU" python3 audit.py "$GEN" "$TESTER" "$WORK/replay" \
    "$DIR/official-seeds.txt" "$DIR/official-inputs.csv" "$DIR/official-scores.csv" "$DIR/official-ranks.json" \
    "$WORK/historical" --binary "$WORK/frozen" --source final_solver.cpp --cores "$CPU"
fi
