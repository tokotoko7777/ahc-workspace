#!/usr/bin/env bash
set -euo pipefail
# bash reproduce.sh /path/to/extracted/tools ./result [cpu] [--formal]
here="$(cd "$(dirname "$0")" && pwd)"
tools="$(realpath "${1:?official tool dir}")";mkdir -p "${2:?result dir}";out="$(realpath "$2")"
pin=(); [[ -z "${3:-}" ]] || pin=(taskset -c "$3")
cd "$here"
cargo build --manifest-path "$tools/Cargo.toml" --release --locked --bin gen --bin tester
gen="$tools/target/release/gen";tester="$tools/target/release/tester"
g++ -std=gnu++23 incumbent.cpp -o "$out/incumbent"
g++ -std=gnu++23 candidate.cpp -o "$out/candidate"
g++ -std=gnu++23 -DAHC069_FORECAST=0 -DAHC069_EXCHANGE=2 -DAHC069_EXTRA=64 candidate.cpp -o "$out/control"
g++ -std=gnu++23 -DAHC069_EXCHANGE=2 -DAHC069_EXTRA=64 candidate.cpp -o "$out/forecast2"
g++ -std=gnu++23 -DAHC069_FORECAST=1 -DAHC069_EXCHANGE=2 -DAHC069_EXTRA=64 candidate.cpp -o "$out/now2"
g++ -std=gnu++23 replay_fast.cpp -o "$out/replay"
g++ -std=gnu++23 geometry_unit.cpp -o "$out/unit"
g++ -std=gnu++23 forecast_benchmark.cpp -o "$out/benchForecast"
"${pin[@]}" "$out/unit"
"${pin[@]}" "$out/benchForecast"
python3 -B generate.py "$gen" "$out/held" 6954444601 48
python3 -B generate.py "$gen" "$out/extra" 6954485501 28
for k in held extra; do
 "${pin[@]}" python3 -B measure.py "$tester" "$out/replay" "$out/$k/in" "$out/$k/meta.csv" "$out/$k.csv" \
   "incumbent=$out/incumbent" "control=$out/control" "now2=$out/now2" "forecast2=$out/forecast2" "candidate=$out/candidate"
done
if [[ ${4:-} == --formal ]]; then
 mkdir -p "$out/official" "$out/rows"
 curl -fLsS https://img.atcoder.jp/ahc069/seeds.txt -o "$out/official/seeds"
 curl -fLsS https://img.atcoder.jp/ahc_standings/ahc069/input.csv -o "$out/official/metadata"
 curl -fLsS https://img.atcoder.jp/ahc_standings/ahc069/result.csv -o "$out/official/historical"
 curl -fLsS https://atcoder.jp/contests/ahc069/results/json -o "$out/official/ranks"
 "$gen" "$out/official/seeds" --dir "$out/cases"
 if [[ -n "${AHC069_CPUS:-}" ]]; then
  bash formal_worker.sh "$tester" "$out/replay" "$out/cases" "$out/official/metadata" "$out/rows" \
     "$out/control" "$out/candidate" "$AHC069_CPUS" "$out/forecast2"
 else
  "${pin[@]}" python3 -B measure.py "$tester" "$out/replay" "$out/cases" "$out/official/metadata" "$out/rows/full-00.csv" \
    "control=$out/control" "candidate=$out/candidate" "forecast2=$out/forecast2" --every-python 23
 fi
 python3 -B official_revisit.py "$out/official" "$out/cases" prior-audit "$out/rows" "$out/audit"
fi

