#!/usr/bin/env bash
set -euo pipefail
if [[ $# -lt 3 ]]; then echo "Usage: $0 path/to/gen path/to/vis new-work [cpu]" >&2; exit 2; fi
GEN=$(realpath "$1"); VIS=$(realpath "$2")
mkdir -p "$3"; WORK=$(realpath "$3"); CPU=7
if [[ $# -ge 4 ]]; then CPU=$4; fi
cd -- "$(dirname "$0")"
export RUST_FONTCONFIG_DLOPEN=1
export PYTHONDONTWRITEBYTECODE=1
# No external optimization flags. The submissions' pragmas are in the file.
g++ -std=c++23 prior.cpp -o "$WORK/prior"
g++ -std=c++23 final_solver.cpp -o "$WORK/frozen"
g++ -std=c++23 -DAHC055_ARM=0 final_solver.cpp -o "$WORK/matched"
g++ -std=c++23 -DAHC055_ARM=1 final_solver.cpp -o "$WORK/dag"
for arm in 0 1 2 3; do
  g++ -std=c++23 -DAHC055_ARM="$arm" -DAHC055_TRACE=1 final_solver.cpp -o "$WORK/arm$arm"
done
g++ -std=c++23 differential.cpp -o "$WORK/differential"
taskset -c "$CPU" "$WORK/differential" | tee "$WORK/differential.txt"
python3 make_study.py > "$WORK/rebuilt.cpp"
cmp "$WORK/rebuilt.cpp" final_solver.cpp
bench() {
  local split=$1; shift
  taskset -c "$CPU" python3 bench.py "$GEN" "$VIS" "$WORK/$split" "$WORK/$split.csv" "$split" "$@"
}
bench dev prior:"$WORK/prior" matched:"$WORK/arm0" dag:"$WORK/arm1" cut:"$WORK/arm3"
bench primary prior:"$WORK/prior" matched:"$WORK/arm0" dag:"$WORK/arm1" cut:"$WORK/arm3"
bench bare prior:"$WORK/prior" matched:"$WORK/matched" dag:"$WORK/dag" frozen:"$WORK/frozen"
if printenv AHC055_SAMPLE_SEEDS >/dev/null; then
  bench sample prior:"$WORK/prior" frozen:"$WORK/frozen" --seed-list "$AHC055_SAMPLE_SEEDS" --limit 50
fi
