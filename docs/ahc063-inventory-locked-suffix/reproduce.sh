#!/usr/bin/env bash
set -euo pipefail
# bash reproduce.sh /path/to/extracted/tools ./result [cpu] [--formal]
here="$(cd "$(dirname "$0")" && pwd)"
tools="$(realpath "${1:?official extracted tool directory}")"
mkdir -p "${2:?output directory}"
out="$(realpath "$2")"
pin=()
[[ -z "${3:-}" ]] || pin=(taskset -c "$3")
cd "$here"
cargo build --manifest-path "$tools/Cargo.toml" --release --locked --bin gen --bin vis
gen="$tools/target/release/gen";vis="$tools/target/release/vis"
g++ -std=gnu++23 incumbent.cpp -o "$out/incumbent"
g++ -std=gnu++23 candidate.cpp -o "$out/candidate"
g++ -std=gnu++23 -DDEFAULT_ARM=1 candidate.cpp -o "$out/control"
g++ -std=gnu++23 -DSTUDY candidate.cpp -o "$out/study"
g++ -std=gnu++23 unit_inventory.cpp -o "$out/unit"
g++ -std=gnu++23 differential.cpp -o "$out/differential"
"${pin[@]}" "$out/unit"
"${pin[@]}" "$out/differential"
python3 -B generate_cases.py "$gen" "$out/held" 6378188701 8 12 28
python3 -B generate_cases.py "$gen" "$out/extra" 6378220701 4 6 14
for x in held extra; do
 "${pin[@]}" python3 -B measure.py "$vis" "$out/$x" "$out/$x/meta.csv" "$out/$x.csv" \
   "incumbent=$out/incumbent" "control=$out/control" "candidate=$out/candidate" \
   "mixed=$out/study,11,1500,48,850"
 python3 -B summarize.py "$out/$x.csv"
done
if [[ ${4:-} == --formal ]]; then
  mkdir -p "$out/official" "$out/formal-inputs" "$out/official-rows"
  curl -fLsS https://img.atcoder.jp/ahc063/seeds.txt -o "$out/official/seeds"
  curl -fLsS https://img.atcoder.jp/ahc_standings/ahc063/input.csv -o "$out/official/metadata"
  curl -fLsS https://img.atcoder.jp/ahc_standings/ahc063/result.csv -o "$out/official/historical"
  curl -fLsS https://atcoder.jp/contests/ahc063/results/json -o "$out/official/rank"
  "$gen" "$out/official/seeds" -v -d "$out/formal-inputs" > "$out/formal-metadata.csv"
  cmp "$out/formal-metadata.csv" "$out/official/metadata"
  if [[ -n "${AHC063_REVISIT_CPUS:-}" ]]; then
   bash formal_worker.sh "$vis" "$out/formal-inputs" "$out/official/metadata" "$out/official-rows" \
     "$out/control" "$out/candidate" "$AHC063_REVISIT_CPUS"
  else
   "${pin[@]}" python3 -B measure.py "$vis" "$out/formal-inputs" "$out/official/metadata" \
     "$out/official-rows/full-00.csv" "control=$out/control" "candidate=$out/candidate"
  fi
  python3 -B revisit_audit.py "$out/official" prior-audit "$out/official-rows" "$out/audit"
fi

