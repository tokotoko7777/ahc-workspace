#!/usr/bin/env bash
# bash run.sh {build|generate|study} ../ahc061-multiplayer-reselection TOOLS OUT CPU
set -euo pipefail
h=$(cd "$(dirname "$0")" && pwd)
step=$1
base=$(realpath "$2")
tools=$(realpath "$3")
mkdir -p "$4"
d=$(realpath "$4")
taskset -pc "${5:-0}" $$ >/dev/null
export AHC061_LOCK=${AHC061_LOCK:-/tmp/ahc-matched-benchmark.lock}
b=$d/controls;mkdir -p "$b" "$d/runs"
t=$tools/target/release/tester
case "$step" in
build)
  python3 -B "$base/make_guard.py" "$b/initial.cpp"
  python3 -B "$h/refine_guard.py" "$b/initial.cpp" "$b/guard.cpp"
  cmp "$h/guard.cpp" "$b/guard.cpp"
  cc(){ g++ -std=gnu++23 "$@"; }
  cc "$h/guard.cpp" -DSTUDY -o "$b/guard"
  cc "$h/test_bonus.cpp" -o "$b/test_bonus"
  cc "$base/old.cpp" -o "$b/old"
  cc "$base/adaptive_prior.cpp" -o "$b/adapt"
  cc "$base/candidate.cpp" -DCHOICE=0 -o "$b/strong"
  cc "$base/candidate.cpp" -DCHOICE=0 -DWIDTH=136 -o "$b/more"
  ;;
generate)
  python3 -B "$base/generate.py" "$tools/target/release/gen" "$d/inputs" confirm
  python3 -B "$h/select_inputs.py" "$base" "$d/inputs"
  ;;
study)
  folder="$d/inputs/active"
  n=$(($(wc -l < "$folder/meta.csv")-1))
  s=$b/guard,6,88,10,8,1250,197512143,0,0
  a=(old="$b/old" adapt="$b/adapt" strong="$b/strong" more="$b/more" shadow=$s,1,0,1 exact=$s,0,0,1
     attack=$s,0,0,2 any=$s,0,0,3 home=$s,0,0,4 return=$s,0,0,5)
  for ((i=0;i<n;i+=4));do
    j=$(( (i/2)%${#a[@]} ))
    python3 -B "$base/bench.py" "$t" "$folder" "$d/runs/batch-$i" --locked \
      --start "$i" --end "$((i+4))" "${a[@]:j}" "${a[@]:0:j}"
  done
  python3 -B "$base/group.py" "$d"/runs/batch-*/cases.csv
  ;;
*) exit 2;;
esac
