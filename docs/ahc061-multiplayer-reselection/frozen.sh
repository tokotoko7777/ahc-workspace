#!/usr/bin/env bash
# bash frozen.sh {build|generate|run|gate} /path/to/tools /path/to/out 6
set -euo pipefail
h=$(cd "$(dirname "$0")" && pwd)
step=$1
tools=$(realpath "$2")
mkdir -p "$3";d=$(realpath "$3")
taskset -pc "${4:-0}" $$ >/dev/null
export AHC061_LOCK=${AHC061_LOCK:-/tmp/ahc-matched-benchmark.lock}
b=$d/controls;mkdir -p "$b" "$d/runs"
t=$tools/target/release/tester
case "$step" in
build)
  cc(){ g++ -std=gnu++23 "$@"; }
  cc "$h/old.cpp" -o "$b/old"
  cc "$h/adaptive_prior.cpp" -o "$b/adapt"
  cc "$h/candidate.cpp" -DCHOICE=0 -o "$b/strong"
  cc "$h/candidate.cpp" -DSHADOW=1 -o "$b/shadow"
  cc "$h/candidate.cpp" -DCHOICE=0 -DWIDTH=136 -o "$b/more"
  cc "$h/candidate.cpp" -o "$b/candidate"
  python3 -B "$h/freeze_meta.py" "$h" "$b" "$t" "$d/freeze.json"
  ;;
generate)
  test -s "$d/freeze.json"
  for k in natural stress;do
    python3 -B "$h/generate.py" "$tools/target/release/gen" "$d/inputs" "$k"
  done
  ;;
run)
  test -s "$d/freeze.json"
  for k in natural stress;do
    n=$(($(wc -l < "$d/inputs/$k/meta.csv")-1))
    for ((i=0;i<n;i+=4));do
      python3 -B "$h/bench.py" "$t" "$d/inputs/$k" "$d/runs/$k-$i" --locked \
        --start "$i" --end "$((i+4))" old="$b/old" adapt="$b/adapt" strong="$b/strong" \
        shadow="$b/shadow" more="$b/more" candidate="$b/candidate"
    done
  done
  ;;
gate)
  python3 -B "$h/hold_gate.py" "$d" "$d/gate.json" "$d/freeze.json"
  ;;
*) exit 2;;
esac
