#!/usr/bin/env bash
set -euo pipefail
if [[ $# -lt 1 || $# -gt 2 ]]; then echo 'usage: bash reproduce.sh NEW_WORKDIR [CPU]' >&2; exit 2; fi
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
if [[ -e "$work" ]]; then echo "use a fresh work directory" >&2; exit 2; fi
pin=()
if [[ "$#" == 2 ]]; then pin=(taskset -c "$2"); fi
mkdir -p "$work"/{official,run}
curl -fSsL https://img.atcoder.jp/ahc034/vImT4eac.zip -o "$work/official/tools.zip"
(
 cd "$work/official"
 sha256sum -c <<'S'
760ada866c10f11d9f914a5934139cfe740556a07f60e2b6c9b4d17148c6c7fe  tools.zip
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin vis
g++ -std=c++23 -O3 "$here/incumbent.cpp" -o "$work/run/prior"
labels=(sign store loan)
for mode in 0 1 2; do
 g++ -std=c++23 -DAHC034_LOANS_FIXED=1 -DAHC034_LOANS_STATS -DAHC034_LOANS_MODE="$mode" "$here/fixed-isolation.cpp" -o "$work/run/${labels[mode]}"
done
g++ -std=c++23 -DAHC034_LOANS_FIXED=1 -DAHC034_LOANS_STATS -DAHC034_LOANS_GEOMETRY=1 "$here/loan.cpp" -o "$work/run/geom_sign"
g++ -std=c++23 -DAHC034_LOANS_FIXED=1 -DAHC034_LOANS_STATS -DAHC034_LOANS_GEOMETRY=2 "$here/loan.cpp" -o "$work/run/geom_loan"
g++ -std=c++23 -DAHC034_LOANS_GEOMETRY=2 "$here/integrated-probe.cpp" -o "$work/run/bare"
g++ -std=c++23 "$here/fixed-isolation.cpp" -o "$work/run/final_fixed"
g++ -std=c++23 "$here/integrated-probe.cpp" -o "$work/run/final"
g++ -std=c++23 -DAHC034_LOANS_STATS -DAHC034_LOANS_MODE=0 "$here/loan.cpp" -o "$work/run/pipeline0"
g++ -std=c++23 -DAHC034_LOANS_STATS -DAHC034_LOANS_MODE=2 "$here/loan.cpp" -o "$work/run/pipeline2"
g++ -std=c++23 "$here/loan.cpp" -o "$work/run/production"
g++ -std=c++23 "$here/test_loan.cpp" -o "$work/run/test_loan"
"${pin[@]}" "$work/run/test_loan"
for part in generate dev fixed geomdev geomhold bare final pipeline production; do
 "${pin[@]}" python3 "$here/benchmark.py" "$work/official/tools" "$work/run" "$part"
done
