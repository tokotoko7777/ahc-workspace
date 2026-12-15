#!/usr/bin/env bash
set -euo pipefail
# Usage: bash reproduce.sh /path/to/new/replay [CPU] [--formal]
here="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "${1:?new work directory}"
out="$(realpath "$1")"
cpu="${2:-}"
runner=()
[[ -z "$cpu" ]] || runner=(taskset -c "$cpu")
mkdir -p "$out/official" "$out/bin"
official="$out/official"
cd "$here"
curl -fSsL https://img.atcoder.jp/ahc023/asprocon10_5XtyY7PgVPtBANvV.zip -o "$official/tools.zip"
echo "0934a5019b97236d97907347f3910feb4fe4bd7c77bf016c76b9f251da08f7e7  $official/tools.zip" | sha256sum -c -
unzip -oq "$official/tools.zip" -d "$official"
cargo build --release --locked --manifest-path "$official/tools/Cargo.toml" --bin gen --bin vis
tool="$official/tools/target/release"
g++ -std=gnu++23 candidate.cpp -o "$out/bin/frozen"
g++ -std=gnu++23 incumbent.cpp -o "$out/bin/incumbent"
g++ -std=gnu++23 -DGRAPH_MS=0 -DGRAPH_REPACK=0 -DSLAB_FREQ=0 candidate.cpp -o "$out/bin/control"
g++ -std=gnu++23 test_access.cpp -o "$out/bin/unit"
g++ -std=gnu++23 -DFAST_PICKER=0 bench_picker.cpp -o "$out/bin/benchOld"
g++ -std=gnu++23 bench_picker.cpp -o "$out/bin/benchNew"
"${runner[@]}" "$out/bin/unit"
"${runner[@]}" "$out/bin/benchOld"
"${runner[@]}" "$out/bin/benchNew"
for group in held extra; do
  mkdir -p "$out/$group"
  (cd "$out/$group"; "$tool/gen" "$here/$group-seeds.txt")
  "${runner[@]}" python3 compare.py "$tool/vis" "$out/$group/in" "$here/$group-seeds.txt" "$out/$group/results.csv" "incumbent=$out/bin/incumbent" "control=$out/bin/control" "frozen=$out/bin/frozen"
done
if [[ "${3:-}" == --formal ]]; then
  cd "$here"
  curl -fSsL https://img.atcoder.jp/ahc023/seeds.txt -o "$official/system-seeds.txt"
  curl -fSsL https://img.atcoder.jp/ahc_standings/ahc023/input.csv -o "$official/input"
  curl -fSsL https://img.atcoder.jp/ahc_standings/ahc023/result.csv -o "$official/result"
  curl -fSsL https://atcoder.jp/contests/ahc023/results/json -o "$official/ranks.json"
  g++ -std=gnu++23 -DAHC023_GATE_POLICY=0 incumbent.cpp -o "$out/bin/phase"
  g++ -std=gnu++23 -DAHC023_GATE_POLICY=0 -DAHC023_CLOSED_WINDOWS incumbent.cpp -o "$out/bin/closed"
  mkdir -p "$out/system"
  (cd "$out/system"; "$tool/gen" "$official/system-seeds.txt")
  "${runner[@]}" python3 compare.py "$tool/vis" "$out/system/in" "$official/system-seeds.txt" "$out/system/base-0.csv" "incumbent=$out/bin/incumbent" "phase=$out/bin/phase" "closed=$out/bin/closed" "frozen=$out/bin/frozen"
  python3 audit_report.py "$official" "$out/system" "$out/audit"
fi
