#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")" && pwd)
work=${1:?Pass a new working directory}
cpu=${2:-none}
mkdir -p "$work"
cd "$work"
work="$PWD"
mkdir -p run
pin=()
if [[ "$cpu" != none ]]; then pin=(taskset -c "$cpu"); fi
if [[ ! -f tools.zip ]]; then curl -fL --retry 2 https://img.atcoder.jp/ahc044/PnJFT8lu.zip -o tools.zip; fi
echo '1d63fb96b1b76ebb383fdc083cff4e9b1864a58dcd580d44e16928fbc9a5962d  tools.zip' | sha256sum -c -
unzip -oq tools.zip
(cd tools; cargo build --release --locked --bin gen --bin vis)
tool="$work/tools/target/release"
g++ -std=c++23 "$ROOT/incumbent.cpp" -o run/saved
for cfg in dev_free:0 dev_both:1 dev_swaps:2; do
  g++ -std=c++23 -DAHC044_TIME=1120 -DAHC044_TRACE=1 -DAHC044_NEW_MODE="${cfg#*:}" "$ROOT/study.cpp" -o "run/${cfg%:*}"
done
for cfg in free:0 both:1 swaps:2; do
  g++ -std=c++23 -DAHC044_TRACE=1 -DAHC044_NEW_MODE="${cfg#*:}" "$ROOT/study.cpp" -o "run/${cfg%:*}"
done
g++ -std=c++23 "$ROOT/rotor_swap_solver.cpp" -o run/bare_swaps
g++ -std=c++23 "$ROOT/free_redirect_solver.cpp" -o run/bare_free
g++ -std=c++23 "$ROOT/both_redirect_solver.cpp" -o run/bare_both
g++ -std=c++23 "$ROOT/unit_test.cpp" -o run/unit
g++ -std=c++23 "$ROOT/fixed_work.cpp" -o run/fixed_work
g++ -std=c++23 "$ROOT/fixed_engines.cpp" -o run/fixed_engines
g++ -std=c++23 "$ROOT/unit_packed.cpp" -o run/unit_packed
"${pin[@]}" run/unit
"${pin[@]}" run/unit_packed
runargs=(--cpu "$cpu" --published tools/seeds.txt --previous "$ROOT/data/prior-benchmark-results.csv" --previous "$ROOT/data/prior-response-results.csv")
B=(python3 "$ROOT/benchmark.py" "$tool" run)
"${B[@]}" dev "${runargs[@]}" --arms saved,dev_free,dev_both,dev_swaps
python3 "$ROOT/fixed_speed.py" run "$cpu" | tee run/fixed_speed.csv
python3 "$ROOT/fixed_engines.py" run "$cpu" | tee run/fixed_engines.csv
"${B[@]}" holdout "${runargs[@]}" --arms free,both,swaps
"${B[@]}" bare "${runargs[@]}" --arms bare_free,bare_both,bare_swaps
python3 "$ROOT/compare.py" run | tee run/analysis.txt
