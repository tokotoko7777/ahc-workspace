#!/usr/bin/env bash
set -euo pipefail
# Usage: bash reproduce.sh /path/to/new/work [cpu] [--formal]
here="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "${1:?new work directory}"
out="$(realpath "$1")"
cpu="${2:-}"
runner=()
[[ -z "$cpu" ]] || runner=(taskset -c "$cpu")
mkdir -p "$out/bin" "$out/official"
cd "$here"
base="$out/official"
curl -fSsL https://img.atcoder.jp/ahc045/jOO09LxU_v2.zip -o "$base/tools.zip"
echo "dfaab9fa13032ab4fd60211ac9194dbdfbaa416e0799d834bb75ac4551e47e03  $base/tools.zip" | sha256sum -c -
unzip -oq "$base/tools.zip" -d "$base"
cargo build --release --locked --manifest-path "$base/tools/Cargo.toml" --bin gen --bin tester
gen="$base/tools/target/release/gen"
tester="$base/tools/target/release/tester"
g++ -std=gnu++23 candidate.cpp -o "$out/bin/frozen"
g++ -std=gnu++23 incumbent.cpp -o "$out/bin/incumbent"
g++ -std=gnu++23 -DAHC045_DIAGNOSTIC -DLATENT_ENABLE=0 candidate.cpp -o "$out/bin/group_only"
g++ -std=gnu++23 -DLATENT_ENABLE=0 -DGROUP_ENABLE=0 -DLONG_PROJECTION candidate.cpp -o "$out/bin/control"
g++ -std=gnu++23 unit_exchange.cpp -o "$out/bin/unit"
g++ -std=gnu++23 benchmark_exchange.cpp -o "$out/bin/bench"
"${runner[@]}" "$out/bin/unit"
"${runner[@]}" "$out/bin/bench"
for group in held extra stress;do
  x="$out/$group"; mkdir -p "$x/in"
  options=()
  if [[ "$group" == stress ]]; then options=(--M 1 --L 15 --W 2500); fi
  "$gen" "$group-seeds.txt" -v -d "$x/in" "${options[@]}" > "$x/meta.csv"
  arms=("incumbent=$out/bin/incumbent" "frozen=$out/bin/frozen")
  if [[ "$group" != stress ]]; then arms+=("control=$out/bin/control" "group_only=$out/bin/group_only"); fi
  "${runner[@]}" python3 validate.py "$tester" "$x/in" "$x/meta.csv" "$x/results.csv" "${arms[@]}"
done
"${runner[@]}" python3 trace_questions.py "$tester" "$out/bin/frozen" "$out/stress/in" "$out/stress/meta.csv" "$out/stress/trace.csv"
"${runner[@]}" python3 trace_questions.py "$tester" "$out/bin/frozen" "$out/held/in" "$out/held/meta.csv" "$out/held/trace.csv" --count 8
if [[ "${3:-}" == --formal ]]; then
  curl -fSsL https://img.atcoder.jp/ahc045/seeds.txt -o "$base/seeds"
  curl -fSsL https://img.atcoder.jp/ahc_standings/ahc045/input.csv -o "$base/input"
  curl -fSsL https://img.atcoder.jp/ahc_standings/ahc045/result.csv -o "$base/result"
  curl -fSsL https://atcoder.jp/contests/ahc045/results/json -o "$base/ranks"
  g++ -std=gnu++23 old.cpp -o "$out/bin/old"
  x="$out/system"; mkdir -p "$x/in"
  "$gen" "$base/seeds" -v -d "$x/in" > "$x/meta.csv"
  cmp "$base/input" "$x/meta.csv"
  "${runner[@]}" python3 validate.py "$tester" "$x/in" "$base/input" "$x/base-0.csv" "old=$out/bin/old" "incumbent=$out/bin/incumbent" "frozen=$out/bin/frozen"
  python3 audit_rank.py "$base" "$x" "$out/audit"
fi
