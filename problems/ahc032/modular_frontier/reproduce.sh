#!/usr/bin/env bash
set -euo pipefail
if [[ $# -lt 1 || $# -gt 2 ]]; then echo "usage: bash reproduce.sh NEW_WORKDIR [CPU]" >&2; exit 2; fi
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
if [[ -e "$work" ]]; then echo "use a fresh work directory" >&2; exit 2; fi
pin=()
if [[ "$#" == 2 ]]; then pin=(taskset -c "$2"); fi
mkdir -p "$work"/{official,run}
curl -fSsL https://img.atcoder.jp/ahc032/e2weanqa.zip -o "$work/official/tools.zip"
(
 cd "$work/official"
 sha256sum -c <<'S'
3de95d18685cfe2cd856038d347c2598a8e1cde177c9ee0022db2d0f69e97225  tools.zip
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin vis
g++ -std=c++23 "$here/incumbent.cpp" -o "$work/run/prior0"
g++ -std=c++23 -O3 "$here/incumbent.cpp" -o "$work/run/prior"
g++ -std=c++23 "$here/chokudai.cpp" -o "$work/run/chokudai"
for arm in sorted3500 fixed3500 forecast3500 control candidate bare; do
 case "$arm" in sorted3500|fixed3500) mode=0;; forecast3500) mode=3;; control) mode=1;; candidate|bare) mode=2;; esac
 flags=(-DAHC032_FRONTIER_STATS -DAHC032_FRONTIER_MODE="$mode")
 if [[ "$arm" == sorted3500 ]]; then flags+=(-DAHC032_GRID=0); fi
 if [[ "$arm" == bare ]]; then flags=(); fi
 g++ -std=c++23 "${flags[@]}" "$here/frontier.cpp" -o "$work/run/$arm"
done
g++ -std=c++23 "$here/test_frontier.cpp" -o "$work/run/test_frontier"
"${pin[@]}" "$work/run/test_frontier"
for part in generate dev holdout bare; do
 "${pin[@]}" python3 "$here/benchmark.py" "$work/official/tools" "$work/run" "$part"
done
