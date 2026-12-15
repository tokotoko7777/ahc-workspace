#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")" && pwd)
d=${1:?Pass a fresh work directory outside the publication pack}
cpu=${2:-none}
mkdir -p "$d"
cd "$d"
work="$PWD"
mkdir -p run
pin=()
if [[ "$cpu" != none ]]; then pin=(taskset -c "$cpu"); fi
if [[ ! -f tools.zip ]]; then curl -fL --retry 2 https://img.atcoder.jp/ahc043/de43f43a9c.zip -o tools.zip; fi
if [[ ! -f official-seeds.txt ]]; then curl -fL --retry 2 https://img.atcoder.jp/ahc043/seeds.txt -o official-seeds.txt; fi
echo 'be1de3e41c6a1b6897a2825635fc308b72b3b434f71a440599b09c32fb16bd70  tools.zip' | sha256sum -c -
echo 'ed5b3f922dc3633bade3f70cc6f1dd1bb3087dba36ce26ce9d4888ce2ec7a247  official-seeds.txt' | sha256sum -c -
unzip -oq tools.zip
(cd tools; cargo build --release --locked --bin gen --bin vis)
tool="$work/tools/target/release"
g++ -std=c++23 -DAHC043_GEOMETRY_CONTROL "$ROOT/incumbent.cpp" -o run/saved_shapes
for it in portfolio:0 profitable:1 joint:2;do
  g++ -std=c++23 -DAHC043_TRACE=1 -DAHC043_MODE="${it#*:}" "$ROOT/study.cpp" -o "run/${it%:*}"
done
g++ -std=c++23 "$ROOT/profitable_solver.cpp" -o run/bare_profitable
g++ -std=c++23 "$ROOT/joint_solver.cpp" -o run/bare_joint
g++ -std=c++23 "$ROOT/unit_test.cpp" -o run/unit
g++ -std=c++23 -DAHC043_FAST_FARE=0 "$ROOT/fixed_work.cpp" -o run/fixed_slow
g++ -std=c++23 "$ROOT/fixed_work.cpp" -o run/fixed_fast
"${pin[@]}" run/unit
opts=(--cpu "$cpu" --published tools/seeds.txt --system official-seeds.txt)
for f in "$ROOT"/data/prior-seeds/*.txt;do opts+=(--previous "$f"); done
B=(python3 "$ROOT/benchmark_new.py" "$tool" run)
"${B[@]}" dev "${opts[@]}" --arms portfolio,saved_shapes,profitable,joint
python3 "$ROOT/fixed_speed.py" run "$cpu" | tee run/fixed_speed.csv
"${B[@]}" holdout "${opts[@]}" --arms portfolio,saved_shapes,profitable,joint
"${B[@]}" stress "${opts[@]}" --arms profitable,joint
"${B[@]}" bare "${opts[@]}" --arms bare_profitable,bare_joint
"${B[@]}" sparse "${opts[@]}" --arms bare_profitable,bare_joint
python3 "$ROOT/compare_new.py" run | tee run/analysis.txt
