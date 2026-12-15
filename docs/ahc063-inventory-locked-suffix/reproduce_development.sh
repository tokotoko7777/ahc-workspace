#!/usr/bin/env bash
set -euo pipefail
# Reproduce the development ablations, in chronological order.
here="$(cd "$(dirname "$0")" && pwd)"
tools="$(realpath "${1:?tools dir}")";mkdir -p "${2:?out dir}";out="$(realpath "$2")"
pin=(); [[ -z "${3:-}" ]] || pin=(taskset -c "$3")
cd "$here"
cargo build --manifest-path "$tools/Cargo.toml" --release --locked --bin gen --bin vis
gen="$tools/target/release/gen";vis="$tools/target/release/vis"
prev=incumbent.cpp
for j in 1 2 3 4; do
 file="$out/v$j.cpp"
 patch -o "$file" "$prev" "retro-v$j.patch"
 g++ -std=gnu++23 -DSTUDY "$file" -o "$out/v$j"
 prev="$file"
done
python3 -B generate_cases.py "$gen" "$out/dev" 6378100401 3 5 12
"${pin[@]}" python3 -B measure.py "$vis" "$out/dev" "$out/dev/meta.csv" "$out/dev.csv" \
  "control=$out/v1,1,720,48,395" "rback=$out/v1,2,720,48,395" "splice=$out/v1,3,720,48,395" "splice2=$out/v1,4,720,48,395" "mixed=$out/v1,5,720,48,395"
python3 -B generate_cases.py "$gen" "$out/pilot" 6378120901 3 5 10
"${pin[@]}" python3 -B measure.py "$vis" "$out/pilot" "$out/pilot/meta.csv" "$out/pilot.csv" \
  "control=$out/v2,1,900,48,505" "rback=$out/v2,2,900,48,505" "splice=$out/v2,3,900,48,505" "shed=$out/v2,6,900,48,505" "combo=$out/v2,7,900,48,505"
python3 -B generate_cases.py "$gen" "$out/window" 6378141701 3 5 14
"${pin[@]}" python3 -B measure.py "$vis" "$out/window" "$out/window/meta.csv" "$out/window.csv" \
  "control=$out/v3,1,1100,48,650" "inv=$out/v3,8,1100,48,650" "invlong=$out/v3,9,1100,48,650" "invsplice=$out/v3,10,1100,48,650"
python3 -B generate_cases.py "$gen" "$out/finaldev" 6378171701 3 4 13
"${pin[@]}" python3 -B measure.py "$vis" "$out/finaldev" "$out/finaldev/meta.csv" "$out/finaldev.csv" \
  "control=$out/v4,1,1500,48,850" "inventory=$out/v4,13,1500,48,850" "combo=$out/v4,14,1500,48,850" "mixed=$out/v4,11,1500,48,850"
g++ -std=gnu++23 incumbent.cpp -o "$out/incumbent"
g++ -std=gnu++23 fixed_probe.cpp -o "$out/fixedProbe"
"${pin[@]}" python3 -B fixed_probe.py "$vis" "$out/finaldev" "$out/finaldev/meta.csv" \
  "$out/incumbent" "$out/fixedProbe" "$out/fixed-probe.csv"
for s in dev pilot window finaldev fixed-probe; do python3 -B summarize.py "$out/$s.csv";done

