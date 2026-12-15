#!/usr/bin/env bash
set -euo pipefail
if [[ $# -lt 1 || $# -gt 2 ]]; then echo 'usage: bash reproduce.sh NEW_WORKDIR [CPU]' >&2; exit 2; fi
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
if [[ -e "$work" ]]; then echo 'use a fresh directory' >&2; exit 2; fi
pin=()
if [[ "$#" == 2 ]]; then pin=(taskset -c "$2"); fi
mkdir -p "$work"/{official,run}
(
 cd "$work/official"
 curl -fsSL https://img.atcoder.jp/ahc039/KNtTkgAy.zip -o tools.zip
 sha256sum -c <<'S'
e9f3a1f20e899e7781eaefcafeb71718a96e96f52822e3204a42be258d037f43  tools.zip
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin vis
g++ -std=c++23 -O3 "$here/incumbent.cpp" -o "$work/run/legacy"
labels=(unused fine mono mesh resource)
for mode in 1 2 3 4; do
 g++ -std=c++23 -DAHC039_CELL_STATS -DAHC039_CELL_MODE="$mode" "$here/topology_cells.cpp" -o "$work/run/${labels[mode]}"
done
g++ -std=c++23 "$here/topology_cells.cpp" -o "$work/run/bare"
for test in test_topology test_transform; do
 g++ -std=c++23 "$here/$test.cpp" -o "$work/run/$test"
 "${pin[@]}" "$work/run/$test"
done
for s in generate dev holdout bare; do
 "${pin[@]}" python3 -B "$here/benchmark.py" "$work/official/tools" "$work/run" "$s"
done
python3 -B "$here/analyze.py" "$work/run/holdout.csv" > "$work/run/shape-attribution.json"
