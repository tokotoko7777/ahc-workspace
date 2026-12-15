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
 curl -fsSL https://img.atcoder.jp/ahc036/e5f02df53f30d36e.zip -o tools.zip
 curl -fsSL https://img.atcoder.jp/ahc036/seeds.txt -o system-seeds.txt
 sha256sum -c <<'S'
6eb27811e0af9703ec36fc8bd44efdec110d1faa762161d4934d0a29d232944b  tools.zip
607aca150bd5f8f062937b02e6d14c15f7661aefbd279f150043e6d7e47f8d3c  system-seeds.txt
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin vis
g++ -std=c++23 "$here/incumbent.cpp" -o "$work/run/prior"
labels=(unused greedy fixed control joint)
for mode in 1 2 3 4; do
 g++ -std=c++23 -DAHC036_STATS -DAHC036_MODE="$mode" "$here/target_frontier.cpp" -o "$work/run/${labels[mode]}"
done
g++ -std=c++23 "$here/target_frontier.cpp" -o "$work/run/bare"
g++ -std=c++23 "$here/test_frontier.cpp" -o "$work/run/test_frontier"
"${pin[@]}" "$work/run/test_frontier"
"${pin[@]}" python3 -B "$here/benchmark.py" "$work/official/tools" "$work/run" generate --system-seeds "$work/official/system-seeds.txt"
for part in dev holdout bare; do
 "${pin[@]}" python3 -B "$here/benchmark.py" "$work/official/tools" "$work/run" "$part"
done
python3 -B "$here/analyze.py" "$work/run" > "$work/run/components-and-lb.json"
