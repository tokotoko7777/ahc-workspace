#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
if [[ -e "$work" ]]; then echo "use a fresh work directory" >&2; exit 2; fi
mkdir -p "$work"/{official,run}
pin=()
if [[ "$#" == 2 ]]; then pin=(taskset -c "$2"); fi
curl -fSsL https://img.atcoder.jp/ahc031/PJcas1sL.zip -o "$work/official/tools.zip"
curl -fSsL https://img.atcoder.jp/ahc031/seeds.txt -o "$work/official/system_seeds.txt"
(
 cd "$work/official"
 sha256sum -c <<'S'
20ca7cfc237ddd37a2ec5cffcaa126b3b47fa1e1d2bd99cfe15066e05e3315fc  tools.zip
16f021f46aad43a81ad05ebf38ed2b6ac813eafacbb6ad98549832218314db8f  system_seeds.txt
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin vis
g++ -std=c++23 "$here/incumbent.cpp" -o "$work/run/frozen"
for arm in base static mobile fixedstart blockstart bare; do
 case "$arm" in base) mode=0;; static) mode=1;; mobile|bare) mode=2;; fixedstart) mode=3;; blockstart) mode=4;; esac
 flags=(-DAHC031_MODE="$mode" -DAHC031_STATS)
 if [[ "$arm" == bare ]]; then flags=(); fi
 g++ -std=c++23 "${flags[@]}" "$here/regimes.cpp" -o "$work/run/$arm"
done
g++ -std=c++23 "$here/test_regimes.cpp" -o "$work/run/test_regimes"
"${pin[@]}" "$work/run/test_regimes"
"${pin[@]}" python3 "$here/benchmark.py" "$work/official/tools" "$work/run" --generate-only
"${pin[@]}" python3 "$here/benchmark.py" "$work/official/tools" "$work/run"
