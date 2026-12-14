#!/usr/bin/env bash
set -euo pipefail
# bash reproduce.sh FRESH_WORK_DIR [CPU]
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
if [[ -e "$work" ]]; then echo "choose a new work directory" >&2; exit 2; fi
mkdir -p "$work"/{official,run}
pin=()
if [[ "$#" -eq 2 ]]; then pin=(taskset -c "$2"); fi
curl -fSsL https://img.atcoder.jp/ahc026/lPQezTZx.zip -o "$work/official/tools.zip"
(
 cd "$work/official"
 sha256sum -c <<'S'
c2c67b391ae3bb5ef48622507773da415b22f3d7926b7a28acf64d50677da46f  tools.zip
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin vis
g++ -std=c++23 -DAHC026_SHORTCUT_MODE=0 -DAHC026_SHORTCUT_STATS "$here/shortcut.cpp" -o "$work/run/archive"
g++ -std=c++23 -DAHC026_SHORTCUT_MODE=1 -DAHC026_SHORTCUT_STATS "$here/shortcut.cpp" -o "$work/run/restarts"
g++ -std=c++23 -DAHC026_SHORTCUT_MODE=3 -DAHC026_SHORTCUT_STATS "$here/shortcut.cpp" -o "$work/run/fixed"
g++ -std=c++23 -DAHC026_SHORTCUT_STATS "$here/shortcut.cpp" -o "$work/run/bridge"
g++ -std=c++23 "$here/shortcut.cpp" -o "$work/run/bare"
g++ -std=c++23 "$here/test_shortcut.cpp" -o "$work/run/test_shortcut"
g++ -std=c++23 "$here/test_incumbent.cpp" -o "$work/run/test_incumbent"
"${pin[@]}" "$work/run/test_shortcut"
"${pin[@]}" python3 "$here/bench.py" "$work/official/tools" "$work/run" --generate-only
"${pin[@]}" "$work/run/test_incumbent" "$work"/run/in/000{0,1,2,3,4,5}.txt
"${pin[@]}" python3 "$here/bench.py" "$work/official/tools" "$work/run"
"${pin[@]}" python3 "$here/tape_frequency.py" "$work/run" "$work/run/tape-frequency.csv"
mkdir "$work/run_v2"
g++ -std=c++23 -DAHC026_FORECAST_MODE=1 -DAHC026_FORECAST_STATS "$here/forecast.cpp" -o "$work/run_v2/restarts"
g++ -std=c++23 -DAHC026_FORECAST_MODE=0 -DAHC026_FORECAST_STATS "$here/forecast.cpp" -o "$work/run_v2/same"
g++ -std=c++23 -DAHC026_FORECAST_STATS "$here/forecast.cpp" -o "$work/run_v2/future"
g++ -std=c++23 "$here/forecast.cpp" -o "$work/run_v2/bare"
"${pin[@]}" python3 "$here/bench_forecast.py" "$work/official/tools" "$work/run_v2" "$work/run/cases.csv"
