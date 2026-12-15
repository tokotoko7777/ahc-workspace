#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "${1:?new directory required}")"
mode="${2:-held}"
cpus="${3:-}"
if [[ -e "$work" ]]; then echo 'Use a new working directory.' >&2; exit 2; fi
mkdir -p "$work/official" "$work/original"
pin=(); [[ -z "$cpus" ]] || pin=(taskset -c "${cpus%% *}")
curl -fSsL https://img.atcoder.jp/ahc051/jdd9gfQC.zip -o "$work/official/tools.zip"
curl -fSsL https://img.atcoder.jp/ahc051/seeds.txt -o "$work/official/seeds"
(
 cd "$work/official"
 sha256sum -c <<'S'
7b6401fb897b9f6909934ebf41a802600c73c74c2cb8999d417fa00701daa054  tools.zip
b61fb5678d480a79e25a50141403e14e8e245d5699e90aa53d4fad893e10dee8  seeds
S
 unzip -q tools.zip
)
tools="$work/official/tools"
cargo build --locked --manifest-path "$tools/Cargo.toml" --release --bin gen --bin vis
for arm in incumbent candidate majority_solver test_edits test_majority bench_acceleration; do
  g++ -std=c++23 "$here/$arm.cpp" -o "$work/$arm"
done
g++ -std=c++23 "$here/library-proposal/test_serial_binary_fit.cpp" -o "$work/test-library"
"${pin[@]}" "$work/test_edits"
"${pin[@]}" "$work/test_majority"
"${pin[@]}" "$work/test-library"
if [[ "$mode" == held || "$mode" == fixed ]]; then
  for phase in dev pilot held-a held-b large small branch major-held; do
    python3 -B "$here/generate.py" "$tools" "$work/official/seeds" "$work/$phase" "$phase"
    diff -u "$here/$phase-seeds.csv" "$work/$phase/metadata.csv"
  done
  if [[ "$mode" == held ]]; then
    g++ -std=c++23 -DAHC051_BUDGET_MS=1690 "$here/incumbent.cpp" -o "$work/prior-extended"
    g++ -std=c++23 -DAHC051_POST_ARM=0 "$here/candidate.cpp" -o "$work/fast"
    for phase in held-a held-b large small; do
      "${pin[@]}" python3 -B "$here/measure.py" "$tools/target/release/vis" "$work/$phase/in" "$work/$phase/metadata.csv" "$work/$phase.csv" \
        prior="$work/prior-extended" fast="$work/fast" candidate="$work/candidate"
    done
    phase=major-held
    "${pin[@]}" python3 -B "$here/measure.py" "$tools/target/release/vis" "$work/$phase/in" "$work/$phase/metadata.csv" "$work/$phase.csv" \
      fast="$work/fast" bridge="$work/candidate" majority="$work/majority_solver"
  else
    "${pin[@]}" "$work/bench_acceleration" "$work"/dev/in/*.txt
    patch -o "$work/mixed.cpp" "$here/majority_solver.cpp" < "$here/experiments/mixed-rows.patch"
    g++ -std=c++23 -I "$work" "$here/bench_mixed.cpp" -o "$work/bench_mixed"
    "${pin[@]}" "$work/bench_mixed" "$work"/dev/in/*.txt
    g++ -std=c++23 "$here/bench_majority_grid.cpp" -o "$work/bench_majority_grid"
    "${pin[@]}" "$work/bench_majority_grid" "$work"/dev/in/*.txt
  fi
elif [[ "$mode" == formal ]]; then
  curl -fSsL https://img.atcoder.jp/ahc_standings/ahc051/input.csv -o "$work/official/inputs"
  curl -fSsL https://img.atcoder.jp/ahc_standings/ahc051/result.csv -o "$work/official/scores"
  curl -fSsL https://atcoder.jp/contests/ahc051/results/json -o "$work/official/ranks"
  (cd "$work/original"; "$tools/target/release/gen" "$work/official/seeds")
  if [[ -z "$cpus" ]]; then cpus="$(python3 -c 'import os; print(min(os.sched_getaffinity(0)))')"; fi
  bash "$here/worker.sh" "$tools/target/release/vis" "$work/original/in" "$work/official/inputs" "$work/incumbent-rows" "$cpus" incumbent="$work/incumbent"
  bash "$here/worker.sh" "$tools/target/release/vis" "$work/original/in" "$work/official/inputs" "$work/bridge-rows" "$cpus" candidate="$work/candidate"
  bash "$here/worker.sh" "$tools/target/release/vis" "$work/original/in" "$work/official/inputs" "$work/majority-rows" "$cpus" majority="$work/majority_solver"
  python3 -B "$here/audit.py" "$work/official" "$work/original/in" "$work/incumbent-rows" "$work/audit" --new "$work/bridge-rows" --new "$work/majority-rows"
else
  echo 'Mode must be held, fixed or formal.' >&2; exit 2
fi
