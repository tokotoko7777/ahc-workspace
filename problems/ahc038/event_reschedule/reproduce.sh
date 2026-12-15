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
 curl -fsSL https://img.atcoder.jp/ahc038/GhBuR36w.zip -o tools.zip
 curl -fsSL https://img.atcoder.jp/ahc038/seeds.txt -o system-seeds.txt
 sha256sum -c <<'S'
17c16e0a69eaba4e199612699bf65ecf7dbc3ac83d297c1a0f6aecf1277dc8c2  tools.zip
c5e999464ec12906e690f995b8d1db2a03a87eec65faff2cecf01263dd035c68  system-seeds.txt
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin vis
g++ -std=c++23 -O3 "$here/incumbent.cpp" -o "$work/run/legacy"
labels=(control joint rewrite anchors)
for mode in 0 1 2 3; do
 g++ -std=c++23 -DAHC038_RESCHEDULE_STATS -DAHC038_RESCHEDULE="$mode" "$here/event_reschedule.cpp" -o "$work/run/${labels[mode]}"
done
for arm in checked unchecked; do
 flags=()
 if [[ "$arm" == checked ]]; then flags=(-DAHC038_REPLAY_HASH); fi
 g++ -std=c++23 -DAHC038_RESCHEDULE_STATS -DAHC038_RESCHEDULE=0 -DAHC038_FIXED_STEPS=160 "${flags[@]}" "$here/event_reschedule.cpp" -o "$work/run/$arm"
done
g++ -std=c++23 "$here/event_reschedule.cpp" -o "$work/run/bare"
g++ -std=c++23 "$here/test_schedule.cpp" -o "$work/run/test_schedule"
"${pin[@]}" "$work/run/test_schedule"
"${pin[@]}" python3 -B "$here/benchmark.py" "$work/official/tools" "$work/run" generate --system-seeds "$work/official/system-seeds.txt"
for part in dev holdout bare; do
 "${pin[@]}" python3 -B "$here/benchmark.py" "$work/official/tools" "$work/run" "$part"
done
"${pin[@]}" python3 -B "$here/check_speed.py" "$work/official/tools" "$work/run"
g++ -std=c++23 "$here/test_matrix_speed.cpp" -o "$work/run/test_matrix_speed"
"${pin[@]}" "$work/run/test_matrix_speed"
python3 -B "$here/analyze.py" "$work/run" > "$work/run/retime-attribution.json"
"${pin[@]}" python3 -B "$here/replay_legacy.py" "$work/official/tools" "$work/run"
