#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
if [[ -e "$work" ]]; then echo "choose a fresh directory" >&2; exit 2; fi
mkdir -p "$work"/{run,official}
pin=()
if [[ "$#" == 2 ]]; then pin=(taskset -c "$2"); fi
curl -fSsL https://img.atcoder.jp/ahc029/45e6da0b06.zip -o "$work/official/tools.zip"
curl -fSsL https://img.atcoder.jp/ahc029/seeds.txt -o "$work/official/system_seeds.txt"
(
 cd "$work/official"
 sha256sum -c <<'S'
eb9ec35da9daae9cc877580edbb82ca5720af96c8d16d39c467b50af25c3eb23  tools.zip
aa53f4b2ae15494c08f8304459afd7523eb10b704394ad1c6a0a92fa052bbe14  system_seeds.txt
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin tester
g++ -std=c++23 "$here/incumbent.cpp" -o "$work/run/old"
for arm in base veto both bare; do
 case "$arm" in base) mode=0;; veto) mode=1;; both|bare) mode=2;; esac
 flags=(-DAHC029_MODE="$mode" -DAHC029_STATS)
 if [[ "$arm" == bare ]]; then flags=(); fi
 g++ -std=c++23 "${flags[@]}" "$here/reroll.cpp" -o "$work/run/$arm"
done
g++ -std=c++23 "$here/test_cash.cpp" -o "$work/run/test_cash"
"${pin[@]}" "$work/run/test_cash"
"${pin[@]}" python3 "$here/test_protocol.py"
"${pin[@]}" python3 "$here/benchmark.py" "$work/official/tools" "$work/run" --generate-only
"${pin[@]}" python3 "$here/benchmark.py" "$work/official/tools" "$work/run"
"${pin[@]}" python3 "$here/audit_first_difference.py" "$work/run"
