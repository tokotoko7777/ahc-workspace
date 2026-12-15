#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")" && pwd)
wd=$(realpath -m "${1:?Specify an output directory}")
mkdir -p "$wd"
cd "$root"
for b in count archived_order_test weighted_test multiset_walk_test multiset_usage; do
 g++ -std=c++23 "$b.cpp" -o "$wd/$b"
done
for b in archived_order_test weighted_test multiset_walk_test multiset_usage; do "$wd/$b"; done
if [[ "${OFFICIAL_TOOLS:-}" ]]; then
 node "$root/bench.mjs" generate "$OFFICIAL_TOOLS" "$wd" "$wd/count"
fi
