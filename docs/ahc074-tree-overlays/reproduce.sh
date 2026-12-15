#!/usr/bin/env bash
set -euo pipefail
# Usage: bash reproduce.sh /path/to/extracted/tools /path/to/build [cpu]
here="$(cd "$(dirname "$0")" && pwd)"
tools="$(realpath "${1:?official extracted tools directory}")"
mkdir -p "${2:?output directory}"
out="$(realpath "$2")"
cpu="${3:-}"
runner=()
[[ -z "$cpu" ]] || runner=(taskset -c "$cpu")
cd "$tools"
cargo build --release --locked --bin gen --bin tester
cd "$here"
g++ -std=gnu++23 candidate.cpp -o "$out/frozen"
g++ -std=gnu++23 legacy.cpp -o "$out/legacy"
g++ -std=gnu++23 -DLEGACY_MS=680 -DAHC074_REFINE_EXACT equal_prefix.cpp -o "$out/strong"
g++ -std=gnu++23 -DHANDLES=12 -DREFINE=0 -DMOTIF_MODE=2 candidate.cpp -o "$out/fixed"
g++ -std=gnu++23 -DMDP_BIAS=0 kernel_test.cpp -o "$out/kernel"
g++ -std=gnu++23 -DMDP_BIAS=0 -DSUFFIX_OVERLAY=1 -DSTICKY=1 kernel_test.cpp -o "$out/kernel_suffix"
"${runner[@]}" "$out/kernel"
"${runner[@]}" "$out/kernel_suffix"
judge="$tools/target/release"
arms=("legacy=$out/legacy" "strong=$out/strong" "fixed=$out/fixed" "frozen=$out/frozen")
for group in held full; do
    "${runner[@]}" python3 verify.py "$judge" "$out/${group}.csv" "$group" "${arms[@]}"
    python3 summarize.py legacy "$out/${group}.csv"
done
"${runner[@]}" python3 verify.py "$judge" "$out/distributed.csv" distributed "${arms[@]}" --inputs "$tools/in"
python3 summarize.py legacy "$out/distributed.csv"
