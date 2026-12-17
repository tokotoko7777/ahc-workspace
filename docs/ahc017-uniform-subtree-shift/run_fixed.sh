#!/usr/bin/env bash
set -euo pipefail
h=$(cd "$(dirname "$0")" && pwd)
inputs=$(realpath "$1");starts=$(realpath "$2")
mkdir -p "$3";out=$(realpath "$3")
taskset -pc "${4:-0}" $$ >/dev/null
b="$out/bin";r="$out/results"
mkdir -p "$b" "$r" "$r/timing" "$r/mixed-timing" "$r/early-timing"
python3 -B "$h/src/build.py" "$b/shift.cpp"
python3 -B "$h/src/build_mixed.py" "$b/shift.cpp" "$b/mixed.cpp"
python3 -B "$h/src/build_early.py" "$b/mixed.cpp" "$b/early.cpp"
for p in test bench tie;do
  python3 -B "$h/src/compare_early.py" "$p" "$b/${p}_early.cpp"
  g++ -std=gnu++23 "$b/${p}_early.cpp" -o "$b/${p}_early"
done
for p in test_shift test_mixed test_tie test_open_tie bench_fixed bench_mixed;do
  g++ -std=gnu++23 -I"$b" "$h/src/$p.cpp" -o "$b/$p"
done
"$b/test_tie" >"$r/tie.txt"
"$b/test_open_tie" >"$r/open-tie.txt"
"$b/tie_early" >"$r/open-early-tie.txt"
"$b/test_shift" 2>"$r/synthetic.txt"
"$b/test_mixed" 2>"$r/mixed-synthetic.txt"
"$b/test_early" 2>"$r/early-synthetic.txt"
for i in $(seq 0 7);do
 f=$(printf '%04d' "$i");s="$starts/$f.out"
 for n in 0 2 4 6;do
  case $n in 0|2)p=test_shift;;4)p=test_mixed;;6)p=test_early;;esac
  "$b/$p" "$s" "$n" <"$inputs/$f.txt" >"$r/$f-arm$n.out" 2>"$r/$f-arm$n.txt"
  cmp "$r/$f-arm0.out" "$r/$f-arm$n.out"
 done
 for n in timing mixed-timing early-timing;do
  case $n in timing)p=bench_fixed;;mixed-timing)p=bench_mixed;;early-timing)p=bench_early;;esac
  "$b/$p" "$s" "$i" <"$inputs/$f.txt" >"$r/$n/$f.txt"
 done
done
python3 -B "$h/src/summarize.py" "$r" >"$r/summary.json"
