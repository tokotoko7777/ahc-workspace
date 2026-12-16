#!/usr/bin/env bash
# Public ports: only authorize exact authentic cases after the predeclared gate.
set -euo pipefail
if (( $# < 4 )); then
  printf '%s\n' 'usage: reproduce.sh OFFICIAL_BIN_DIR OFFICIAL_SEEDS WORK {compile|kernel|pilot|fixed|dev1|dev2|dev3|dev4|dev5|held|formal} [CPU or CSV CPU list, baseline archive for formal]' >&2
  exit 2
fi
bin="$(cd "$1" && pwd)"
official_seeds="$(realpath "$2")"
mkdir -p "$3"; work="$(cd "$3" && pwd)"
mode=$4
cpu=${5:-3}
here="$(cd "$(dirname "$0")" && pwd)"
cd "$here"
mkdir -p "$work"/{bin,source,result}
build_one(){
  local name=$1
  if [[ -f "source/$name.cpp" ]];then
    g++ -std=gnu++23 "source/$name.cpp" -o "$work/bin/$name"
  elif [[ "$name" == incumbent ]];then
    g++ -std=gnu++23 incumbent.cpp -o "$work/bin/$name"
  elif [[ "$name" == candidate ]];then
    g++ -std=gnu++23 candidate.cpp -o "$work/bin/$name"
  else
    local recipe;recipe=$(awk -F '\t' -v n="$name" '$1==n{print $2;exit}' BUILDS.tsv)
    mapfile -t argv < <(printf '%s\n' "$recipe" | tr ' ' '\n')
    python3 -B build.py "$work/source/$name.cpp" "${argv[@]}"
    g++ -std=gnu++23 "$work/source/$name.cpp" -o "$work/bin/$name"
  fi
}
mkcohort(){
  python3 -B cohorts.py "$bin/gen" "$official_seeds" "$work" "$1"
  if [[ -f "manifests/$1.json" ]];then cmp "manifests/$1.json" "$work/$1/manifest.json";fi
}
run_arms(){
  local name=$1;shift
  local -a spec=()
  local k
  for k in "$@";do build_one "$k";spec+=("$k=$work/bin/$k");done
  python3 -B bench.py "$bin/vis" "$work/$name" "$work/result/$name.csv" "${spec[@]}" --cpu "$cpu" --resume
}
case "$mode" in
 compile)
  build_one candidate
  ;;
 kernel)
  python3 -B build.py "$work/source/generated-region.cpp" --region 10
  python3 -B build.py "$work/source/generated-rotate.cpp" --route 23 --route-cut 3 --route-tie --rotation 81
  g++ -std=gnu++23 -I "$work/source" test_region.cpp -o "$work/bin/test_region"
  g++ -std=gnu++23 -I "$work/source" -DA23_TEST_ROTATE test_reparent.cpp -o "$work/bin/test_reparent"
  g++ -std=gnu++23 tests/monotone-upper-memo-test.cpp -o "$work/bin/test_memo"
  for k in test_region test_reparent test_memo; do taskset -c "$cpu" "$work/bin/$k"; done
  ;;
 pilot|dev1|dev2|dev3|dev4|dev5)
  mkcohort "$mode"
  case "$mode" in
    pilot) run_arms "$mode" incumbent j1 j4 j4bits ;;
    dev1) run_arms "$mode" incumbent virt oldlong tree treew regionw rank14 rank24 rank21 ;;
    dev2) run_arms "$mode" incumbent tree treew dead routeshamd route0d route2d routetied ;;
    dev3) run_arms "$mode" incumbent treew deadw longtail adaptive routematch routenear regionmatch regrow regrow_wide ;;
    dev4) run_arms "$mode" incumbent treew front front_w doorwork rotatematch growlong ;;
    dev5) run_arms "$mode" treew longtail routenear regrow_wide ;;
  esac
  ;;
 fixed)
  mkcohort fixed
  for n in fast0 virtfix treefix deadfix; do build_one "$n";done
  python3 -B bench.py "$bin/vis" "$work/fixed" "$work/result/fixed.csv" \
   raw="$work/bin/fast0" virtual="$work/bin/virtfix" indexed="$work/bin/treefix" memo="$work/bin/deadfix" \
   --cpu "$cpu" --scoring fixed --repeat 2 --resume
  ;;
 held)
  test -s FREEZE.json
  refs=$(python3 -c 'import json; print(" ".join(json.load(open("FREEZE.json"))["refs"]))')
  for phase in holdout stress; do
    mkcohort "$phase"
    # refs entries are frozen static arm names.
    # shellcheck disable=SC2086
    run_arms "$phase" candidate $refs
  done
  # shellcheck disable=SC2086
  python3 -B gate.py "$work/result" candidate $refs > "$work/result/GATE_RESULT.json"
  ;;
 formal)
  # Replaying the dedicated authentic runner requires genuine official ZIP,
  # input.csv, result.csv, seeds.txt, frozen source/binary, and a positive gate.
  test "$#" -ge 6
  test -s "$work/result/GATE_RESULT.json"
  python3 -c 'import json,sys; assert json.load(open(sys.argv[1]))["eligible"]' "$work/result/GATE_RESULT.json"
  baseline="$(realpath "$6")"
  d="$(dirname "$official_seeds")"
  test -f "$d/input" && test -f "$d/result"
  build_one candidate
  python3 -B - "$work/bin/candidate" "$work/binary-freeze.json" <<'PY'
import hashlib,json,sys
from pathlib import Path
q=json.loads(Path("FREEZE.json").read_text())
assert hashlib.sha256(Path("candidate.cpp").read_bytes()).hexdigest()==q["source_sha256"]
q["binary_sha256"]=hashlib.sha256(Path(sys.argv[1]).read_bytes()).hexdigest()
Path(sys.argv[2]).write_text(json.dumps(q))
PY
  mkdir -p "$work/authentic" "$work/authentic-run"
  [[ -d "$work/authentic/in" ]] || (cd "$work/authentic"; "$bin/gen" "$official_seeds")
  IFS=',' read -r -a cpus <<< "$cpu"
  pids=()
  for ((i=0;i<${#cpus[@]};++i));do
    taskset -c "${cpus[i]}" python3 -B replay_shard.py "$bin" "$work/authentic/in" "$official_seeds" \
      "$work/bin/candidate" "$work/authentic-run" "$work/binary-freeze.json" "$work/result/GATE_RESULT.json" \
      --worker "$i" --workers "${#cpus[@]}" &
    pids+=("$!")
  done
  for pid in "${pids[@]}";do wait "$pid";done
  python3 -B formal_compare.py "$d" "$baseline" "$work/authentic/in" "$work/authentic-run" "$work/result/authentic"
  ;;
 *) exit 2 ;;
esac
