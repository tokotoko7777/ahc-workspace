#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
if [[ -e "$work" ]]; then echo "use a fresh work directory" >&2; exit 2; fi
mkdir -p "$work"/{official,run}
pin=()
if [[ "$#" == 2 ]]; then pin=(taskset -c "$2"); fi
curl -fSsL https://img.atcoder.jp/ahc028/fWRno7xB.zip -o "$work/official/tools.zip"
(
 cd "$work/official"
 sha256sum -c <<'S'
16fda683fa619a2082686403ddfd8a54817d5f73d0bc0244babf577aba0d51e0  tools.zip
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin vis
g++ -std=c++23 "$here/incumbent.cpp" -o "$work/run/frozen"
for arm in base window cheap rotation bare; do
 case "$arm" in base) mode=0;; window) mode=1;; cheap) mode=2;; rotation|bare) mode=3;; esac
 flags=(-DAHC028_MODE="$mode" -DAHC028_STATS)
 if [[ "$arm" == bare ]]; then flags=(); fi
 g++ -std=c++23 "${flags[@]}" "$here/rotation.cpp" -o "$work/run/$arm"
done
g++ -std=c++23 "$here/test_conditioned.cpp" -o "$work/run/test_conditioned"
"${pin[@]}" python3 "$here/benchmark.py" "$work/official/tools" "$work/run" --generate-only
"${pin[@]}" python3 "$here/benchmark.py" "$work/official/tools" "$work/run"
"${pin[@]}" "$work/run/test_conditioned" "$work"/run/in/000{0,1,2,3,4,5,6,7}.txt
