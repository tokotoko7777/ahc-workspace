#!/usr/bin/env bash
set -euo pipefail
# bash reproduce.sh NEW_WORK_DIR [CPU_ID]
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
if [[ -e "$work" ]]; then echo "choose a new work directory" >&2; exit 2; fi
mkdir -p "$work"/{official,run}
pin=()
if [[ "$#" -eq 2 ]]; then pin=(taskset -c "$2"); fi
curl -fSsL https://img.atcoder.jp/ahc023/asprocon10_5XtyY7PgVPtBANvV.zip -o "$work/official/tools.zip"
curl -fSsL https://img.atcoder.jp/ahc023/seeds.txt -o "$work/official/system-seeds.txt"
(
 cd "$work/official"
 sha256sum -c <<'S'
0934a5019b97236d97907347f3910feb4fe4bd7c77bf016c76b9f251da08f7e7  tools.zip
0c2ffe8037c0c232ed9775b89a892fc1f68709a1582c83fd6bb609244cefcf32  system-seeds.txt
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin vis
g++ -std=c++23 -DAHC023_GATE_POLICY=0 -DAHC023_GATE_DIAGNOSTICS "$here/gate.cpp" -o "$work/run/archive"
g++ -std=c++23 -DAHC023_GATE_POLICY=1 -DAHC023_GATE_DIAGNOSTICS "$here/gate.cpp" -o "$work/run/single"
g++ -std=c++23 -DAHC023_GATE_DIAGNOSTICS "$here/gate.cpp" -o "$work/run/gate"
g++ -std=c++23 "$here/gate.cpp" -o "$work/run/bare"
g++ -std=c++23 "$here/test_gate.cpp" -o "$work/run/unit"
"$work/run/unit"
"${pin[@]}" python3 "$here/bench.py" "$work/official/tools" "$work/run"
mkdir "$work/run_v2"
g++ -std=c++23 -DAHC023_GATE_POLICY=3 -DAHC023_GATE_DIAGNOSTICS "$here/gate-batch.cpp" -o "$work/run_v2/pinned"
g++ -std=c++23 -DAHC023_GATE_DIAGNOSTICS "$here/gate-batch.cpp" -o "$work/run_v2/released"
g++ -std=c++23 "$here/gate-batch.cpp" -o "$work/run_v2/bare"
g++ -std=c++23 "$here/test_batch.cpp" -o "$work/run_v2/unit"
"$work/run_v2/unit"
"@{pin[@]}" python3 "$here/bench_joint.py" "$work/official/tools" "$work/run_v2"
