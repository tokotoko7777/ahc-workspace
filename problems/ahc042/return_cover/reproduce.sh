#!/usr/bin/env bash
# Single-threaded contest solver timings; pinned if a CPU is requested.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")" && pwd)
work=${1:?Pass a fresh working directory outside the pack.}
cpu=${2:-none}
mkdir -p "$work"
cd "$work"
work="$PWD"
mkdir -p run
pin=()
if [[ "$cpu" != none ]]; then pin=(taskset -c "$cpu"); fi
if [[ ! -f tools.zip ]]; then curl -fL --retry 2 https://img.atcoder.jp/ahc042/cnhLtdRT.zip -o tools.zip; fi
echo '9435144959a13c67a4b9428ceb474057de86ecb331a3b3c1ad98cc74031dbb69  tools.zip' | sha256sum -c -
unzip -oq tools.zip
(cd tools; cargo build --locked --release --bin gen --bin vis)
tool="$work/tools/target/release"
g++ -std=c++23 -DAHC042_PREP=1 "$ROOT/incumbent.cpp" -o run/saved_prep
for cfg in dev_extended:0 dev_full:1 dev_last:2 audit:3; do
  limit=540
  if [[ "$cfg" == audit:* ]]; then limit=1350; fi
  g++ -std=c++23 -DAHC042_TIME="$limit" -DAHC042_TRACE=1 -DAHC042_MODE="${cfg#*:}" "$ROOT/study_v1.cpp" -o "run/${cfg%:*}"
done
for cfg in audit2:3 dev_parallel:4; do
  limit=540
  if [[ "$cfg" == audit2:* ]]; then limit=1350; fi
  g++ -std=c++23 -DAHC042_TIME="$limit" -DAHC042_TRACE=1 -DAHC042_MODE="${cfg#*:}" "$ROOT/study.cpp" -o "run/${cfg%:*}"
done
for cfg in extended:0 full:1 parallel:4; do
  g++ -std=c++23 -DAHC042_TIME=950 -DAHC042_TRACE=1 -DAHC042_MODE="${cfg#*:}" "$ROOT/study.cpp" -o "run/${cfg%:*}"
done
g++ -std=c++23 "$ROOT/extended_solver.cpp" -o run/bare_extended
g++ -std=c++23 "$ROOT/parallel_solver.cpp" -o run/bare_parallel
g++ -std=c++23 "$ROOT/unit_test.cpp" -o run/unit
"${pin[@]}" run/unit
python3 "$ROOT/cut_oracle.py"
options=(--cpu "$cpu" --published tools/seeds.txt --previous "$ROOT/data/prior-benchmark-results.csv" --previous "$ROOT/data/prior-prep-results.csv")
python3 "$ROOT/benchmark_v1.py" "$tool" run dev "${options[@]}" --arms saved_prep,audit,dev_extended,dev_full,dev_last
python3 "$ROOT/benchmark.py" "$tool" run dev --label dev2 "${options[@]}" --arms audit2,dev_extended,dev_parallel
python3 "$ROOT/benchmark.py" "$tool" run holdout "${options[@]}" --arms extended,full,parallel
python3 "$ROOT/benchmark.py" "$tool" run bare "${options[@]}" --arms bare_extended,bare_parallel
python3 "$ROOT/compare.py" run | tee run/analysis.txt
