#!/usr/bin/env bash
# bash reproduce.sh {check|build|proof|dev|triangle|cover|cover-study} TOOLS WORK CPU
set -euo pipefail
h=$(cd "$(dirname "$0")" && pwd)
s=${1:-check}
if [[ $s == check ]];then cd "$h";sha256sum --quiet -c FILES.sha256;exit;fi
tools=$(realpath "$2");mkdir -p "$3";d=$(realpath "$3")
cpu=${4:-0};taskset -pc "$cpu" $$ >/dev/null
b=$d/bin;out=$d/run
mkdir -p "$b" "$out"
gen="$tools/target/release/gen";vis="$tools/target/release/vis"
if [[ ! -x $gen || ! -x $vis ]];then
  cargo build --locked --release --manifest-path "$tools/Cargo.toml" --bin gen --bin vis
fi
make_input(){
  python3 -B "$h/cases.py" "$gen" "$out" "$h" "$1" "$2"
  if test -f "$h/results/$1-manifest.json";then cmp "$out/$1/manifest.json" "$h/results/$1-manifest.json";fi
}
case $s in
build)
  bash "$h/build_arms.sh" "$b" "$cpu"
  ;;
proof)
  [[ -x $b/test_envelope ]] || bash "$h/build_arms.sh" "$b" "$cpu"
  make_input proof 8
  "$b/test_envelope"
  g++ -std=gnu++23 "$h/example_envelope.cpp" -o "$b/example"
  "$b/example"
  g++ -std=gnu++23 "$h/test_partition.cpp" -o "$b/test_partition"
  "$b/test_partition"
  for f in "$out"/proof/in/*.txt;do
    "$b/test_envelope" real <"$f"
    "$b/fixed_work" <"$f"
  done
  ;;
dev)
  [[ -x $b/study ]] || bash "$h/build_arms.sh" "$b" "$cpu"
  make_input dev 8
  bash "$h/run.sh" "$tools" "$b" "$out" dev "$cpu" 0 8
  python3 -B "$h/stats.py" "$out/dev" pair >"$out/dev/summary.json"
  python3 -B "$h/objective_audit.py" "$out/dev" pair >"$out/dev/objective_audit.json"
  ;;
triangle)
  [[ -x $b/study ]] || bash "$h/build_arms.sh" "$b" "$cpu"
  python3 -B "$h/build_tri.py" "$b/kernel.cpp" "$b/tri.cpp"
  g++ -std=gnu++23 "$b/tri.cpp" -DAHC017_DIAG -DAHC017_STUDY -DAHC017_TOTAL_MS=4450 -DAHC017_REPAIR_MS=1250 -o "$b/tri"
  ;;
cover)
  if [[ ! -f $b/tri.cpp ]];then bash "$h/reproduce.sh" triangle "$tools" "$d" "$cpu";fi
  python3 -B "$h/build_cover.py" "$b/tri.cpp" "$b/covered.cpp"
  g++ -std=gnu++23 -I"$b" "$h/test_cover.cpp" -o "$b/test_cover"
  "$b/test_cover"
  g++ -std=gnu++23 "$h/example_pair_cover.cpp" -o "$b/example_cover"
  "$b/example_cover"
  # Reuse the reproduced dev-shadow outputs if available.
  if test -d "$out/dev/results";then
    for i in $(seq 0 7);do
      f=$(printf '%04d' "$i")
      "$b/test_cover" "$out/dev/results/batch-$i/$f-shadow.out" "$i" <"$out/dev/in/$f.txt"
    done
  fi
  ;;
cover-study)
  [[ -x $b/study ]] || bash "$h/build_arms.sh" "$b" "$cpu"
  python3 -B "$h/build_tri.py" "$b/kernel.cpp" "$b/tri.cpp"
  python3 -B "$h/build_cover.py" "$b/tri.cpp" "$b/cover-study.cpp"
  g++ -std=gnu++23 "$b/cover-study.cpp" -DAHC017_DIAG -DAHC017_STUDY -DAHC017_TOTAL_MS=4450 -DAHC017_REPAIR_MS=700 -o "$b/cover-study"
  make_input later 6
  bash "$h/cover_trial.sh" "$tools" "$b" "$out" "$cpu" 0 6
  python3 -B "$h/stats.py" "$out/later" cover >"$out/later/summary.json"
  python3 -B "$h/objective_audit.py" "$out/later" cover >"$out/later/objective_audit.json"
  ;;
*) exit 2;;
esac
