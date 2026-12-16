#!/usr/bin/env bash
set -euo pipefail

# Use official 'gen'/'vis' Cargo.lock binaries, not other contestants' tools.
if [[ $# -lt 3 || $# -gt 4 ]]; then
  echo "Usage: $0 OFFICIAL_TOOLS_DIR WORK_DIR {smoke|fixed|development|holdout|public100|all} [CPU]" >&2
  exit 2
fi
official=$(cd "$1" && pwd)
mkdir -p "$2"
work=$(cd "$2" && pwd)
mode=$3; cpu=${4:-2}
here=$(cd "$(dirname "$0")" && pwd)
cd "$here"
gen="$official/target/release/gen"; vis="$official/target/release/vis"
if [[ ! -x $gen || ! -x $vis ]]; then
  (cd "$official" && cargo build --release --locked --bin gen --bin vis)
fi
cxx=${CXX:-g++}
mkdir -p "$work"/{bin,cases,results}
bin="$work/bin"; cases="$work/cases"; res="$work/results"
compile() { local src=$1 naam=$2; shift 2; "$cxx" -std=gnu++23 "$@" "$src" -o "$bin/$naam"; }
gen_cases() {
  python3 -B cohorts.py "$gen" prior.seeds "$cases" "$1"
  cmp "$1.manifest.json" "$cases/$1/manifest.json"
}
paired() {
  local phase=$1 out=$2
  shift 2
  python3 -B bench.py "$vis" "$cases/$phase" "$res/$out.csv" "$@" --cpu "$cpu" --resume
}
timed_controls() {
  compile frozen.cpp old
  compile fast-frontier.cpp speed
  compile fast-frontier.cpp extra -DAHC068_MS=1810
}
run_smoke() {
  gen_cases official100
  compile candidate.cpp candidate
  taskset -c "$cpu" "$bin/candidate" < "$cases/official100/input/0000.txt" > "$res/smoke.out"
  (cd "$res" && "$vis" "$cases/official100/input/0000.txt" smoke.out)
  PYTHONDONTWRITEBYTECODE=1 python3 - "$cases/official100/input/0000.txt" "$res/smoke.out" <<'PY'
import sys
from pathlib import Path
from verify_initial import replay
print(replay(*(Path(x).read_bytes() for x in sys.argv[1:])))
PY
}
run_fixed() {
  gen_cases fixed
  "$cxx" -std=gnu++23 library-proposal/test_active_strip.cpp -o "$bin/test-active-strip"
  "$bin/test-active-strip"
  "$cxx" -std=gnu++23 test_exact_triple.cpp -o "$bin/test-exact-triple"
  "$bin/test-exact-triple"
  python3 -B test_two_sided.py
  python3 -B test_rendezvous.py
  compile candidate.cpp fixed -DAHC068_TEST_ROUTES=14
  sed 's/^#define AHC068_SUFFIX_REUSE 1$/#define AHC068_SUFFIX_REUSE 0/' candidate.cpp > "$work/candidate-whole.cpp"
  compile "$work/candidate-whole.cpp" whole -DAHC068_TEST_ROUTES=14
  paired fixed finalist-fixed old="$bin/whole" finalist="$bin/fixed" --scoring fixed --max-t 12
  python3 -B summary.py "$res/finalist-fixed.csv" --out "$res/finalist-fixed.json"
  python3 - "$res/finalist-fixed.json" <<'PY'
from pathlib import Path
import json,sys
s=json.loads(Path(sys.argv[1]).read_text())['finalist-fixed']['finalist']['overall']
assert s['n']==s['identical']==24
PY
}
run_development() {
  gen_cases finaldev; timed_controls
  compile dual-tape.cpp dual; compile dual-tape-rich.cpp dualrich
  compile expand-dual.cpp expand; compile expand-suffix.cpp otherparent
  paired finaldev dev-final-long old="$bin/old" speed="$bin/speed" extra="$bin/extra" otherparent="$bin/otherparent" dual="$bin/dual" dualrich="$bin/dualrich" expand="$bin/expand"
  python3 -B summary.py "$res/dev-final-long.csv" --out "$res/dev-final-long.json"
}
run_holdout() {
  timed_controls
  compile candidate.cpp candidate
  for phase in holdout stress; do
    gen_cases "$phase"
    paired "$phase" "$phase" old="$bin/old" speed="$bin/speed" extra="$bin/extra" finalist="$bin/candidate"
    python3 -B summary.py "$res/$phase.csv" --out "$res/$phase.json"
    python3 -B summary.py "$res/$phase.csv" --old speed --out "$res/$phase-vs-speed.json"
  done
}
run_public() {
  gen_cases official100; timed_controls
  compile candidate.cpp candidate
  paired official100 public100 old="$bin/old" speed="$bin/speed" finalist="$bin/candidate"
  python3 -B summary.py "$res/public100.csv" --out "$res/public100.json"
  python3 -B summary.py "$res/public100.csv" --old speed --out "$res/public100-vs-speed.json"
}
case $mode in
  smoke) run_smoke;;
  fixed) run_fixed;;
  development) run_development;;
  holdout) run_holdout;;
  public100) run_public;;
  all) run_fixed; run_development; run_holdout; run_public;;
  *) echo "Unknown mode $mode" >&2; exit 2;;
esac
