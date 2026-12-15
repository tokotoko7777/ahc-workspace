#!/usr/bin/env bash
set -euo pipefail
if [[ $# -lt 1 || $# -gt 2 ]]; then echo 'usage: bash reproduce.sh NEW_WORKDIR [CPU]' >&2; exit 2; fi
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
if [[ -e "$work" ]]; then echo "use a fresh work directory" >&2; exit 2; fi
pin=()
if [[ "$#" == 2 ]]; then pin=(taskset -c "$2"); fi
mkdir -p "$work"/{official,run}
curl -fSsL https://img.atcoder.jp/ahc033/ELSlXTEw.zip -o "$work/official/tools.zip"
curl -fSsL https://img.atcoder.jp/ahc033/seeds.txt -o "$work/official/system_seeds.txt"
(
 cd "$work/official"
 sha256sum -c <<'S'
7ed433050fed2d0eba0794cf7df2898b54f3e17cd6d2904403e86d970e4c7b77  tools.zip
502228d18e6d0d00f92654ad85f13945fc1d2865f69df352aee061a53ebf3cfa  system_seeds.txt
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin vis
g++ -std=c++23 "$here/incumbent.cpp" -o "$work/run/prior"
labels=(copy coarse event coarse_once event_once mixed serial)
for mode in 0 1 2 3 4 5 6; do
 g++ -std=c++23 -DAHC033_TEMPORAL_STATS -DAHC033_TEMPORAL_MODE="$mode" "$here/temporal.cpp" -o "$work/run/${labels[mode]}"
done
g++ -std=c++23 "$here/temporal.cpp" -o "$work/run/bare"
g++ -std=c++23 "$here/test_temporal.cpp" -o "$work/run/test_temporal"
"${pin[@]}" "$work/run/test_temporal"
export PYTHONDONTWRITEBYTECODE=1
for part in generate dev holdout bare; do
 "${pin[@]}" python3 "$here/benchmark.py" "$work/official/tools" "$work/run" "$part"
done
for part in dev holdout; do
 "${pin[@]}" python3 "$here/lower_bound.py" "$work/run" "$part"
done
