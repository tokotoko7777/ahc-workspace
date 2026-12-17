#!/usr/bin/env bash
# Next development only. Not a rerun, replacement or alteration of the held-out gate.
# bash next_guard.sh build|generate|run TOOLS HOLDOUT EMPTY_NEXT_DIR CPU
set -euo pipefail
h=$(cd "$(dirname "$0")" && pwd)
step=$1;tools=$(realpath "$2");held=$(realpath "$3")
mkdir -p "$4";d=$(realpath "$4")
taskset -pc "${5:-0}" $$ >/dev/null
b=$d/bin
mkdir -p "$b" "$d/runs"
export AHC061_LOCK=${AHC061_LOCK:-/tmp/ahc-matched-benchmark.lock}
base=$held/controls
case "$step" in
build)
  python3 -B "$h/make_guard.py" "$b/guard.cpp"
  g++ -std=gnu++23 -DSTUDY "$b/guard.cpp" -o "$b/guard"
  g++ -std=gnu++23 -I"$b" "$h/test_guard.cpp" -o "$b/test_guard"
  sha256sum "$b/guard.cpp"
  ;;
generate)
  python3 -B "$h/hold_gate.py" "$held" "$held/gate.json" "$held/freeze.json" --audit > /dev/null
  python3 -B "$h/generate.py" "$tools/target/release/gen" "$d/inputs" confirm
  python3 -B - "$held" "$d" <<'PY'
import sys,csv
from pathlib import Path
held,d=map(Path,sys.argv[1:])
existing={z['seed'] for n in ('natural','stress') for z in csv.DictReader((held/'inputs'/n/'meta.csv').open())}
new={z['seed'] for z in csv.DictReader((d/'inputs'/'confirm'/'meta.csv').open())}
assert len(existing)==77 and len(new)==48 and existing.isdisjoint(new)
PY
  ;;
run)
  test -s "$held/gate.json"
  s=$b/guard,6,88,10,8,1250,197512143,0,0
  for ((i=0;i<48;i+=5));do
    python3 -B "$h/bench.py" "$tools/target/release/tester" "$d/inputs/confirm" "$d/runs/guard-$i" --mp --locked \
      --start "$i" --end "$((i+5))" old="$base/old" adapt="$base/adapt" strong="$base/strong" more="$base/more" \
      shadow=$s,1,0,1 exact=$s,0,0,1 broad=$s,0,0,2 any=$s,0,0,3
  done
  python3 -B "$h/group.py" "$d"/runs/guard-*/cases.csv
  ;;
*) exit 2;;
esac
