#!/usr/bin/env bash
# Official Rust tools, GNU C++23 and Python 3. No extra optimizer flags.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")" && pwd)
work=${1:?Pass a fresh writable directory}
cpu=${2:-none}
mkdir -p "$work"
cd "$work"
work="$PWD"
mkdir -p run
pin=()
if [[ "$cpu" != none ]]; then pin=(taskset -c "$cpu"); fi
if [[ ! -f tools.zip ]]; then curl -fL --retry 2 https://img.atcoder.jp/ahc041/m0Bwp9WL.zip -o tools.zip; fi
echo '8ff26edd91a700f08a4798a997a559b60f37d1a32217bfbaf63b8122bcec1386  tools.zip' | sha256sum -c -
unzip -oq tools.zip
(cd tools; cargo build --release --locked --bin gen --bin vis)
tools="$work/tools/target/release"
g++ -std=c++23 "$ROOT/incumbent.cpp" -o run/old140
for it in dev_old:480 old1350:1350; do
  g++ -std=c++23 -DAHC041_TIME="${it#*:}" "$ROOT/incumbent.cpp" -o "run/${it%:*}"
done
for it in dev_stage:0 dev_single:1 dev_pair:2; do
  g++ -std=c++23 -DAHC041_TRACE=1 -DAHC041_TIME=480 -DAHC041_MODE="${it#*:}" "$ROOT/study_v1.cpp" -o "run/${it%:*}"
done
for it in dev_cont:3 dev_finish:4; do
  g++ -std=c++23 -DAHC041_TRACE=1 -DAHC041_TIME=480 -DAHC041_MODE="${it#*:}" "$ROOT/study.cpp" -o "run/${it%:*}"
done
for it in cont:3 finish:4; do
  g++ -std=c++23 -DAHC041_TRACE=1 -DAHC041_MODE="${it#*:}" "$ROOT/study.cpp" -o "run/${it%:*}"
done
g++ -std=c++23 "$ROOT/terminal_solver.cpp" -o run/bare_terminal
sed 's/^#define AHC041_TIME 140/#define AHC041_TIME 1350/' "$ROOT/incumbent.cpp" > old_single.cpp
g++ -std=c++23 old_single.cpp -o run/bare_old
for f in unit_test deadline_test fixed_post; do g++ -std=c++23 "$ROOT/$f.cpp" -o "run/$f"; done
"${pin[@]}" run/unit_test | tee run/oracle.txt
"${pin[@]}" run/deadline_test
RUN=(python3 "$ROOT/benchmark.py" "$tools" run --cpu "$cpu" --published tools/seeds.txt)
for f in "$ROOT"/data/prior-seeds/*.txt; do RUN+=(--previous "$f"); done
"${RUN[@]}" dev --arms old140,dev_old,dev_stage,dev_single,dev_pair
mv run/dev run/dev_v1
python3 "$ROOT/fixed_benchmark.py" "$tools" run "$cpu" "$ROOT/data/fixed-start" | tee run/fixed.csv
"${RUN[@]}" dev --arms dev_old,dev_cont,dev_finish
"${RUN[@]}" holdout --arms old1350,cont,finish
"${RUN[@]}" bare --arms bare_old,bare_terminal
python3 "$ROOT/compare.py" run
