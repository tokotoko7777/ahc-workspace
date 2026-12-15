#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "${1:?new working directory required}")"
mode="${2:-held}"; cpus="${3:-}"
if [[ -e "$work" ]]; then echo "Use a fresh working directory" >&2; exit 2; fi
mkdir -p "$work/official" "$work/original"
pin=(); [[ -z "$cpus" ]] || pin=(taskset -c "${cpus%% *}")
curl -fSsL https://img.atcoder.jp/ahc048/lI5DXOAV.zip -o "$work/official/tools.zip"
curl -fSsL https://img.atcoder.jp/ahc048/seeds.txt -o "$work/official/seeds"
(
cd "$work/official"
sha256sum -c <<'S'
109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb  tools.zip
e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04  seeds
S
unzip -q tools.zip
)
tools="$work/official/tools"; vis="$tools/target/release/vis"; gen="$tools/target/release/gen"
cargo build --locked --release --manifest-path "$tools/Cargo.toml" --bin gen --bin vis
for name in incumbent candidate fraction_portfolio test_assignment test_recipe; do
  g++ -std=c++23 "$here/$name.cpp" -o "$work/$name"
done
"${pin[@]}" "$work/test_assignment"
"${pin[@]}" "$work/test_recipe"
if [[ "$mode" == held || "$mode" == fixed || "$mode" == portfolio ]]; then
  for split in dev pilot held-a held-b stress fraction hybrid-pilot hybrid-held; do
    python3 -B "$here/generate.py" "$tools" "$work/official/seeds" "$work/$split" "$split"
    diff -u "$here/$split-seeds.csv" "$work/$split/manifest.csv"
  done
  if [[ "$mode" == held ]]; then
    g++ -std=c++23 -DAHC048_ARM=10 "$here/candidate.cpp" -o "$work/extra"
    for split in held-a held-b stress; do
      "${pin[@]}" python3 -B "$here/measure.py" "$vis" "$work/$split/in" "$work/$split/manifest.csv" "$work/$split.csv" \
        incumbent="$work/incumbent" extra="$work/extra" candidate="$work/candidate"
    done
  elif [[ "$mode" == portfolio ]]; then
    g++ -std=c++23 "$here/library-proposal/test_rectangular_assignment.cpp" -o "$work/test-rectangular-library"
    "${pin[@]}" "$work/test-rectangular-library"
    g++ -std=c++23 -DAHC048_ARM=10 "$here/candidate.cpp" -o "$work/extra"
    g++ -std=c++23 "$here/fraction_bus_study.cpp" -o "$work/fraction-study"
    g++ -std=c++23 "$here/test_fraction_kd.cpp" -o "$work/test-fraction-kd"
    "${pin[@]}" "$work/test-fraction-kd" "$work"/fraction/in/*.txt
    "${pin[@]}" python3 -B "$here/bench_scorers.py" "$work/fraction-study" "$work"/fraction/in/*.txt
    "${pin[@]}" python3 -B "$here/measure.py" "$vis" "$work/hybrid-held/in" "$work/hybrid-held/manifest.csv" "$work/portfolio-held.csv" \
      candidate="$work/candidate" extra="$work/extra" portfolio="$work/fraction_portfolio" --fractions --fast-scorer --compare-scorers
  else
    patch -o "$work/with-pairs.cpp" "$here/candidate.cpp" < "$here/experiments/bounded-pairing.patch"
    for n in 0 1 2 3 4 5; do
      g++ -std=c++23 -I "$work" -DAHC048_FIXED_ARM="$n" "$here/fixed_trace.cpp" -o "$work/fixed$n"
    done
    g++ -std=c++23 "$here/bench_assignment.cpp" -o "$work/bench-assignment"
    "${pin[@]}" "$work/bench-assignment" "$work"/dev/in/*.txt
    "${pin[@]}" python3 -B "$here/measure.py" "$vis" "$work/dev/in" "$work/dev/manifest.csv" "$work/fixed-trace.csv" \
      greedy="$work/fixed0" routing="$work/fixed1" recipe="$work/fixed2" recipe_and_drop="$work/fixed3" \
      all="$work/fixed4" matched="$work/fixed5"
  fi
elif [[ "$mode" == formal ]]; then
  curl -fSsL https://img.atcoder.jp/ahc_standings/ahc048/input.csv -o "$work/official/inputs"
  curl -fSsL https://img.atcoder.jp/ahc_standings/ahc048/result.csv -o "$work/official/scores"
  curl -fSsL https://atcoder.jp/contests/ahc048/results/json -o "$work/official/ranks"
  "$gen" "$work/official/seeds" -v -d "$work/original/in" > "$work/original/generated.csv"
  diff -u <(tr -d '\r' < "$work/official/inputs") <(tr -d '\r' < "$work/original/generated.csv")
  if [[ -z "$cpus" ]]; then cpus="$(python3 -c 'import os; print(min(os.sched_getaffinity(0)))')"; fi
  for name in incumbent candidate; do
    bash "$here/worker.sh" "$vis" "$work/original/in" "$work/official/inputs" "$work/$name-rows" "$cpus" "$name=$work/$name"
  done
  bash "$here/worker.sh" "$vis" "$work/original/in" "$work/official/inputs" "$work/portfolio-rows" "$cpus" portfolio="$work/fraction_portfolio" --fractions --fast-scorer
  python3 -B "$here/audit.py" "$work/official" "$work/original/in" "$work/incumbent-rows" "$work/audit" --new "$work/candidate-rows" --new "$work/portfolio-rows"
else
  echo 'Mode must be held, fixed, portfolio, or formal' >&2; exit 2
fi
