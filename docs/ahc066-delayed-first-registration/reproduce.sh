#!/usr/bin/env bash
set -euo pipefail
# bash reproduce.sh /path/to/extracted/tools ./results [cpu] [--formal]
here="$(cd "$(dirname "$0")" && pwd)"
tools="$(realpath "${1:?extracted official tool path}")"
mkdir -p "${2:?output dir}"
out="$(realpath "$2")"
pin=()
[[ -z "${3:-}" ]] || pin=(taskset -c "$3")
cd "$here"
cargo build --manifest-path "$tools/Cargo.toml" --release --locked --bin gen --bin vis
gen="$tools/target/release/gen";vis="$tools/target/release/vis"
g++ -std=gnu++23 incumbent.cpp -o "$out/incumbent"
g++ -std=gnu++23 candidate.cpp -o "$out/candidate"
g++ -std=gnu++23 -DAHC066_DELAY=0 candidate.cpp -o "$out/control"
g++ -std=gnu++23 -DAHC066_DELAY=0 -DAHC066_FEEDBACK=0 candidate.cpp -o "$out/mutations"
g++ -std=gnu++23 startup_unit.cpp -o "$out/unit"
"${pin[@]}" "$out/unit"
python3 -B gen_cases.py "$gen" "$out/held" 6653207001 48
python3 -B gen_cases.py "$gen" "$out/extra" 6653230301 32
for name in held extra; do
 "${pin[@]}" python3 -B measure.py "$vis" "$out/$name/in" "$out/$name/meta.csv" "$out/$name.csv" \
  "incumbent=$out/incumbent" "control=$out/control" "candidate=$out/candidate" "mutations=$out/mutations"
done
if [[ ${4:-} == --formal ]]; then
 mkdir -p "$out/official" "$out/rows"
 curl -fLsS https://img.atcoder.jp/ahc066/seeds.txt -o "$out/official/seeds"
 curl -fLsS https://img.atcoder.jp/ahc_standings/ahc066/input.csv -o "$out/official/inputs"
 curl -fLsS https://img.atcoder.jp/ahc_standings/ahc066/result.csv -o "$out/official/scores"
 curl -fLsS https://atcoder.jp/contests/ahc066/results/json -o "$out/official/ranks"
 "$gen" "$out/official/seeds" --dir "$out/cases"
 if [[ -n "${AHC066_CPUS:-}" ]]; then
   bash formal_worker.sh "$vis" "$out/cases" "$out/official/inputs" "$out/rows" "$out/control" "$out/candidate" "$AHC066_CPUS"
 else
   "${pin[@]}" python3 -B measure.py "$vis" "$out/cases" "$out/official/inputs" "$out/rows/full-00.csv" \
    "control=$out/control" "candidate=$out/candidate"
 fi
 python3 -B compare_official.py "$out/official" "$out/cases" prior-audit "$out/rows" "$out/audit"
fi

