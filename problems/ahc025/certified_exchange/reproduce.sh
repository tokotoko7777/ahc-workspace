#!/usr/bin/env bash
set -euo pipefail
# Usage: bash reproduce.sh NEW_WORK_DIR [CPU]
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
if [[ -e "$work" ]]; then echo "choose a fresh work directory" >&2; exit 2; fi
mkdir -p "$work"/{official,run}
pin=()
if [[ "$#" -eq 2 ]]; then pin=(taskset -c "$2"); fi
curl -fSsL https://img.atcoder.jp/ahc025/tNvZmDfV.zip -o "$work/official/tools.zip"
curl -fSsL https://img.atcoder.jp/ahc025/seeds.txt -o "$work/official/system-seeds.txt"
(
 cd "$work/official"
 sha256sum -c <<'S'
ac864127f401f74403a464f45d4188ba65e5caa680ab42e2f14bd6824710fdfe  tools.zip
8a39261299bef0387172c0e0c4523c49b0cb993efd4f702ec7cf5124cf5b4c55  system-seeds.txt
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin tester
g++ -std=c++23 -DAHC025_CERTIFIED=0 -DAHC025_CERT_DIAGNOSTICS "$here/certify.cpp" -o "$work/run/frozen"
g++ -std=c++23 -DAHC025_CERT_DIAGNOSTICS "$here/certify.cpp" -o "$work/run/certificate"
g++ -std=c++23 "$here/certify.cpp" -o "$work/run/bare"
g++ -std=c++23 "$here/test_certify.cpp" -o "$work/run/test_cert"
"${pin[@]}" "$work/run/test_cert"
"${pin[@]}" python3 "$here/bench.py" "$work/official/tools" "$work/run"
mkdir "$work/run_v2"
g++ -std=c++23 -DAHC025_DOMINANCE=0 -DAHC025_CERT_DIAGNOSTICS "$here/prune.cpp" -o "$work/run_v2/frozen"
g++ -std=c++23 -DAHC025_CERT_DIAGNOSTICS "$here/prune.cpp" -o "$work/run_v2/pruned"
g++ -std=c++23 "$here/prune.cpp" -o "$work/run_v2/bare"
g++ -std=c++23 "$here/test_prune.cpp" -o "$work/run_v2/test_prune"
"${pin[@]}" "$work/run_v2/test_prune"
"${pin[@]}" python3 "$here/bench.py" "$work/official/tools" "$work/run_v2" --dominance --exclude-cases "$work/run/cases.csv"
