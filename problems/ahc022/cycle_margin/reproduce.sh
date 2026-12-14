#!/usr/bin/env bash
# Usage: bash reproduce.sh <new-work-directory> [one isolated CPU number]
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
if [[ -e "$work" ]]; then echo "choose a fresh work directory" >&2; exit 2; fi
mkdir -p "$work/official" "$work/run"
pin=()
if [[ "$#" -eq 2 ]]; then pin=(taskset -c "$2"); fi
curl -fSsL https://img.atcoder.jp/ahc022/u4u4grds7n.zip -o "$work/official/tools.zip"
curl -fSsL https://img.atcoder.jp/ahc022/seeds.txt -o "$work/official/system-seeds.txt"
(
 cd "$work/official"
 sha256sum -c <<'S'
d4bc4f50335717fe862a2d822c500fdb5d09addd638c5b3518e247ee660ff58d  tools.zip
2154215b63e063812cf2bb0ee2370c5193ae4682a3f7ce260e82a52a07663206  system-seeds.txt
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin tester --bin gen
g++ -std=c++23 "$here/cycle-rebuild.cpp" -o "$work/run/exchange"
g++ -std=c++23 -DAHC022_REBUILD_POLICY=0 "$here/cycle-rebuild.cpp" -o "$work/run/frozen"
g++ -std=c++23 -DAHC022_REBUILD_POLICY=1 "$here/cycle-rebuild.cpp" -o "$work/run/row"
g++ -std=c++23 "$here/test_forcing.cpp" -o "$work/run/test_forcing"
"$work/run/test_forcing"
"@{pin[@]}" python3 "$here/bench.py" "$work/official/tools" "$work/run"
