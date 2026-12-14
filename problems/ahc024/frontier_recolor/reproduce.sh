#!/usr/bin/env bash
set -euo pipefail
# Usage: bash reproduce.sh NEW_DIR [isolated_CPU_number]
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
if [[ -e "$work" ]]; then echo "choose a fresh work directory" >&2; exit 2; fi
mkdir -p "$work"/{official,run}
pin=()
if [[ "$#" -eq 2 ]]; then pin=(taskset -c "$2"); fi
curl -fSsL https://img.atcoder.jp/ahc024/AU5KcDyn.zip -o "$work/official/tools.zip"
(
 cd "$work/official"
 sha256sum -c <<'S'
dc2c6f5c9a4c11f11d625270ca3e407fda15cb38db01fac4c18b1b7133c3ea23  tools.zip
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin vis
g++ -std=c++23 -DAHC024_FRONTIER_MODE=0 -DAHC024_FRONTIER_DIAGNOSTICS "$here/frontier.cpp" -o "$work/run/archive"
g++ -std=c++23 -DAHC024_FRONTIER_MODE=1 -DAHC024_FRONTIER_DIAGNOSTICS "$here/frontier.cpp" -o "$work/run/restarts"
g++ -std=c++23 -DAHC024_FRONTIER_DIAGNOSTICS "$here/frontier.cpp" -o "$work/run/frontier"
g++ -std=c++23 "$here/frontier.cpp" -o "$work/run/bare"
g++ -std=c++23 "$here/test_frontier.cpp" -o "$work/run/unit"
"${pin[@]}" "$work/run/unit"
g++ -std=c++23 "$here/test_seam.cpp" -o "$work/run/seam-test"
"${pin[@]}" python3 "$here/bench.py" "$work/official/tools" "$work/run" --generate-only
"${pin[@]}" "$work/run/seam-test" "$work"/run/in/000{0,1,2,3,4,5,6,7}.txt
"${pin[@]}" python3 "$here/bench.py" "$work/official/tools" "$work/run"
