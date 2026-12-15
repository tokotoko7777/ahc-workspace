#!/usr/bin/env bash
set -euo pipefail
# bash reproduce.sh /path/to/extracted/tools ./fresh-run [cpu] [--formal]
here="$(cd "$(dirname "$0")" && pwd)"
tools="$(realpath "${1:?official extracted tools directory}")"
mkdir -p "${2:?output directory}"
out="$(realpath "$2")"
cpu="${3:-}"
pin=()
[[ -z "$cpu" ]] || pin=(taskset -c "$cpu")
cd "$here"
cargo build --manifest-path "$tools/Cargo.toml" --release --locked --bin gen --bin tester
gen="$tools/target/release/gen"
tester="$tools/target/release/tester"
g++ -std=gnu++23 incumbent.cpp -o "$out/incumbent"
g++ -std=gnu++23 candidate.cpp -o "$out/frozen"
g++ -std=gnu++23 adaptive.cpp -o "$out/adaptFrozen"
g++ -std=gnu++23 static.cpp -o "$out/staticFrozen"
g++ -std=gnu++23 -DBELIEF_MODE=0 -DEXTRA_FINAL=95 candidate.cpp -o "$out/control"
g++ -std=gnu++23 unit_belief.cpp -o "$out/unit"
g++ -std=gnu++23 bench_alias.cpp -o "$out/speedAlias"
g++ -std=gnu++23 -DALIASES=0 bench_alias.cpp -o "$out/speedNoAlias"
g++ -std=gnu++23 calibrate.cpp -o "$out/calibOld"
g++ -std=gnu++23 -DADAPT_ROOT=1 calibrate.cpp -o "$out/calibNew"
"${pin[@]}" "$out/unit"
"${pin[@]}" "$out/speedNoAlias"
"${pin[@]}" "$out/speedAlias"
for c in held extra; do
  x="$out/$c"; mkdir -p "$x/in"
  "$gen" "$c-seeds.txt" -v -d "$x/in" > "$x/meta.csv"
  "${pin[@]}" python3 compare.py "$tester" "$x/in" "$x/meta.csv" "$x/results.csv" "incumbent=$out/incumbent" "control=$out/control" "prefix=$out/frozen" "adaptive=$out/adaptFrozen"
done
"${pin[@]}" python3 calibration.py "$tester" "$out/incumbent" "$out/held/in" "$out/held/meta.csv" "$out/calibOld" "$out/calibNew" "$out/held/calibration.csv"
for u in 1 4 5; do
  x="$out/strata$u"; mkdir -p "$x/in"
  "$gen" "u$u-seeds.txt" -v --U "$u" -d "$x/in" > "$x/meta.csv"
  "${pin[@]}" python3 compare.py "$tester" "$x/in" "$x/meta.csv" "$x/results.csv" "incumbent=$out/incumbent" "prefix=$out/frozen" "adaptive=$out/adaptFrozen"
done
"${pin[@]}" python3 compare.py "$tester" "$out/held/in" "$out/held/meta.csv" "$out/held/ablation.csv" "frozen_prefix=$out/frozen" "frozen_static=$out/staticFrozen"
"${pin[@]}" python3 compare.py "$tester" "$out/extra/in" "$out/extra/meta.csv" "$out/extra/static.csv" "static=$out/staticFrozen"
if [[ ${4:-} == --formal ]]; then
  off="$out/official"; x="$out/system"; mkdir -p "$off" "$x/in"
  curl -fLsS https://img.atcoder.jp/ahc061/seeds.txt -o "$off/seeds"
  curl -fLsS https://img.atcoder.jp/ahc_standings/ahc061/input.csv -o "$off/metadata"
  curl -fLsS https://img.atcoder.jp/ahc_standings/ahc061/result.csv -o "$off/historical"
  curl -fLsS https://atcoder.jp/contests/ahc061/results/json -o "$off/rank"
  "$gen" "$off/seeds" -v -d "$x/in" > "$x/metadata"
  cmp "$off/metadata" "$x/metadata"
  "${pin[@]}" python3 compare.py "$tester" "$x/in" "$off/metadata" "$x/inc-0.csv" "incumbent=$out/incumbent"
  "${pin[@]}" python3 compare.py "$tester" "$x/in" "$off/metadata" "$x/fin-0.csv" "control=$out/control" "prefix=$out/frozen" "adaptive=$out/adaptFrozen"
  "${pin[@]}" python3 compare.py "$tester" "$x/in" "$off/metadata" "$x/stat-0.csv" "static=$out/staticFrozen"
  python3 audit_rank.py "$off" "$x/in" "$x" "$out/audit"
fi
