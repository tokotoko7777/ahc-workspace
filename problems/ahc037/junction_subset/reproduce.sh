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
 curl -fsSL https://img.atcoder.jp/ahc037/WneGTzJP.zip -o tools.zip
 sha256sum -c <<'S'
2cabb0d33a2af69d250b753038ba065fd67de02b32911ac3769e6f8fa74774bf  tools.zip
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin vis
g++ -std=c++23 -O3 -DAHC037_STATS -DAHC037_MODE=0 "$here/junction_subset.cpp" -o "$work/run/heap"
labels=(heap same fixed control joint)
for mode in 1 2 3 4; do
 g++ -std=c++23 -DAHC037_STATS -DAHC037_MODE="$mode" "$here/junction_subset.cpp" -o "$work/run/${labels[mode]}"
done
g++ -std=c++23 "$here/junction_subset.cpp" -o "$work/run/bare"
g++ -std=c++23 "$here/test_subset.cpp" -o "$work/run/test_subset"
g++ -std=c++23 -O3 "$here/test_subset.cpp" -o "$work/run/test_subset_O3"
"${pin[@]}" "$work/run/test_subset"
"${pin[@]}" "$work/run/test_subset_O3"
for part in generate dev holdout bare; do
 "${pin[@]}" python3 -B "$here/benchmark.py" "$work/official/tools" "$work/run" "$part"
done
"${pin[@]}" python3 -B "$here/memory_smoke.py" "$work/run" > "$work/run/memory.log"
