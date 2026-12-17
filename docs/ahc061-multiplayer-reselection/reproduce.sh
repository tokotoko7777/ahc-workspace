#!/usr/bin/env bash
# bash reproduce.sh check
# bash reproduce.sh {build|proof|dev|front|speed|frontier} /path/to/tools /path/to/work 6
set -euo pipefail
h=$(cd "$(dirname "$0")" && pwd)
mode=${1:-check}
if [[ "$mode" == check ]]; then
  cd "$h";sha256sum --quiet -c FILES.sha256;exit
fi
tools=$(realpath "${2:?unpacked official tools directory}")
mkdir -p "${3:?out}"
out=$(realpath "$3")
cpu=${4:-0}
taskset -pc "$cpu" $$ > /dev/null
export AHC061_LOCK=${AHC061_LOCK:-/tmp/ahc-matched-benchmark.lock}
bin="$out/bin";mkdir -p "$bin"
gen="$tools/target/release/gen"
tester="$tools/target/release/tester"
if [[ ! -x "$gen" || ! -x "$tester" ]];then
 cargo build --locked --release --manifest-path "$tools/Cargo.toml" --bin gen --bin tester
fi
cc(){ g++ -std=gnu++23 "$@"; }
build(){
  cc "$h/old.cpp" -o "$bin/old"
  cc -DSTUDY "$h/old.cpp" -o "$bin/old_study"
  cc "$h/adaptive_prior.cpp" -o "$bin/adapt"
  for n in 1 4 5;do
    cc -DSTUDY "$h/v$n.cpp" -o "$bin/v$n"
  done
  cp "$h/v1.cpp" "$h/advance.py" "$h/coupling.py" "$bin/"
  python3 -B "$bin/advance.py" "$bin/v2.cpp"
  python3 -B "$bin/coupling.py" "$bin/v3.cpp"
  cc -DSTUDY "$bin/v2.cpp" -o "$bin/v2"
  cc -DSTUDY "$bin/v3.cpp" -o "$bin/v3"
}
make_input(){
 python3 -B "$h/generate.py" "$gen" "$out/inputs" "$1"
 cmp "$out/inputs/$1/meta.csv" "$h/seeds/$1.csv"
}
run(){
 local split=$1;local tag=$2;shift 2
 python3 -B "$h/bench.py" "$tester" "$out/inputs/$split" "$out/runs/$tag" "$@"
}
case "$mode" in
  build)
    build
  ;;
  dev)
    [[ -x "$bin/v5" ]] || build
    for x in dev pilot;do make_input "$x";done
    run dev baseline old="$bin/old" adapt="$bin/adapt" strong="$bin/old_study",6,88,10,8,1250
    s=$bin/v1,6,32,8,8,1300,197512143
    run dev initial --mp old32=$s,0,0,0 shadow=$s,1,0,1 root=$s,1,0,0 eps=$s,0,1,0 both=$s,1,1,0 frozenlead=$s,2,1,0 reserve=$s,3,1,0 mean=$s,1,2,0
    s=$bin/v1,6,44,10,8,1530,197512143
    run pilot pilot --mp old44=$s,0,0,0 shadow=$s,1,0,1 root=$s,1,0,0 eps=$s,0,1,0 both=$s,1,1,0 frozenlead=$s,2,1,0
    s=$bin/v2,6,32,8,8,1550,197512143,1,1,0
    run dev tactics --mp both=$s,0 max=$s,1 geo=$s,2 mix=$s,3 leader=$s,4 roots=$s,5 weak=$s,6
    s=$bin/v3,6,32,8,8,1550,197512143,1
    run dev coupling --mp both=$s,1,0,0 mixed=$s,3,0,0 greedy=$s,4,0,0 future=$s,5,0,0 cv=$s,1,0,7 cvhalf=$s,1,0,8 cvweak=$s,1,0,9 weak=$s,1,0,10
  ;;
  proof)
    r="$out/runs";mkdir -p "$r"
    if [[ ! -e "$r/pilot/cases.csv" ]]; then
      [[ -x "$bin/v5" ]] || build
      for x in dev pilot;do make_input "$x";done
      run dev baseline old="$bin/old"
      s=$bin/v1,6,44,10,8,1530,197512143
      run pilot pilot --mp old44=$s,0,0,0 root=$s,1,0,0 eps=$s,0,1,0 both=$s,1,1,0
    fi
    for f in test_cdf_example example_connectivity test_connectivity;do
      cc "$h/$f.cpp" -o "$bin/$f"; "$bin/$f"
    done
    for f in test_cdf test_replay test_speed diagnose;do
      cc "$h/$f.cpp" -o "$bin/$f"
      python3 -B "$h/check.py" "$out/inputs/dev" "$r/baseline" old "$bin/$f" "$r/$f.txt"
    done
    python3 -B "$h/check.py" "$out/inputs/pilot" "$r/pilot" old44 "$bin/diagnose" "$r/diag_pilot.txt"
    python3 -B "$h/summarize_checks.py" "$r" diagnose diag_pilot > "$r/checks.json"
    python3 -B "$h/instrument.py" "$bin/inspect.inc"
    cc -I"$bin" "$h/first_difference.cpp" -o "$bin/first_difference"
    python3 -B "$h/first_difference.py" "$out/inputs/pilot" "$r/pilot" "$bin/first_difference" "$r/branch.csv"
    for step in trajectory safety lifetime;do
      python3 -B "$h/$step.py" "$out/inputs/pilot" "$r/pilot" "$r/branch.csv" "$r"
    done
    AHC061_FIXED_CUT=1 python3 -B "$h/lifetime.py" "$out/inputs/pilot" "$r/pilot" "$r/branch.csv" "$r"
  ;;
  front)
    [[ -x "$bin/v5" ]] || build
    make_input front
    bash "$h/front.sh" "$bin" "$out/inputs/front" "$tester" "$out/runs"
    python3 -B "$h/group.py" "$out"/runs/front*/cases.csv
    python3 -B "$h/paired.py" "$out/runs" front >"$out/runs/paired_front.json"
  ;;
  frontier)
    python3 -B "$h/make_guard.py" "$bin/guard.cpp"
    cc -I"$bin" "$h/test_guard.cpp" -o "$bin/test_guard"
    python3 -B "$h/check.py" "$out/inputs/pilot" "$out/runs/pilot" old44 "$bin/test_guard" "$out/runs/test_guard.txt"
    cc "$h/latent.cpp" -o "$bin/latent"
    python3 -B "$h/latent.py" "$bin/latent" "$out"
    OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 python3 -B "$h/frontier.py" "$out"
  ;;
  speed)
    [[ -x "$bin/v5" ]] || build
    make_input test
    s=6,24,7,8,1590,197512143
    run test speed --mp early="$bin/v4",$s,0,1,0,0 fast="$bin/v5",$s,0,1,0,0
  ;;
  *) exit 2;;
esac
