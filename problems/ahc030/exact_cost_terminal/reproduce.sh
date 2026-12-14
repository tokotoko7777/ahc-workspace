#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
if [[ -e "$work" ]]; then echo "use a fresh work directory" >&2; exit 2; fi
mkdir -p "$work"/{official,run}
pin=()
if [[ "$#" == 2 ]]; then pin=(taskset -c "$2"); fi
curl -fSsL https://img.atcoder.jp/ahc030/awGA15Om_v3.zip -o "$work/official/tools.zip"
curl -fSsL https://img.atcoder.jp/ahc030/seeds.txt -o "$work/official/system_seeds.txt"
(
  cd "$work/official"
  sha256sum -c <<'S'
a4fb47c576734b848977db04cd61ce3192b57b15ff3e5fbea116a5fc64be7f7c  tools.zip
45933552af3c557ff53d4e1397ef9fe10cedea89f10fe8140ceb489569dacea2  system_seeds.txt
S
  unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin tester
g++ -std=c++23 "$here/incumbent.cpp" -o "$work/run/base"
for arm in joint guess survey bare; do
  case "$arm" in joint) mode=1;; guess) mode=2;; survey|bare) mode=3;; esac
  flags=(-DAHC030_MODE="$mode" -DAHC030_STATS)
  if [[ "$arm" == bare ]]; then flags=(); fi
  g++ -std=c++23 "${flags[@]}" "$here/cost_terminal.cpp" -o "$work/run/$arm"
done
g++ -std=c++23 "$here/test_terminal.cpp" -o "$work/run/test_terminal"
"${pin[@]}" "$work/run/test_terminal"
"${pin[@]}" python3 "$here/test_protocol.py"
"${pin[@]}" python3 "$here/benchmark.py" "$work/official/tools" "$work/run" --generate-only
"${pin[@]}" python3 "$here/benchmark.py" "$work/official/tools" "$work/run"
"${pin[@]}" python3 "$here/audit_binary.py" "$work/run"
