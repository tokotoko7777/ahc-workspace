#!/usr/bin/env bash
set -euo pipefail
if [[ $# -lt 1 || $# -gt 2 ]]; then echo 'usage: bash reproduce.sh NEW_WORKDIR [CPU]' >&2; exit 2; fi
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
if [[ -e "$work" ]]; then echo "use a fresh work directory" >&2; exit 2; fi
pin=()
if [[ "$#" == 2 ]]; then pin=(taskset -c "$2"); fi
mkdir -p "$work"/{official,run}
curl -fSsL https://img.atcoder.jp/ahc035/F5dI2O6U.zip -o "$work/official/tools.zip"
(
 cd "$work/official"
 sha256sum -c <<'S'
65c6519f921863e5772e4a2391d49a8462e85351d2cb5744e62e68ce21d5018e  tools.zip
S
 unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$work/official/tools/Cargo.toml" --bin gen --bin tester
g++ -std=c++23 -O3 "$here/incumbent.cpp" -o "$work/run/prior"
labels=(copy one two long)
for mode in 0 1 2 3; do
 g++ -std=c++23 -DAHC035_ROLLOUT_STATS -DAHC035_ROLLOUT_MODE="$mode" "$here/two_generation.cpp" -o "$work/run/${labels[mode]}"
done
g++ -std=c++23 "$here/two_generation.cpp" -o "$work/run/bare"
g++ -std=c++23 "$here/test_rollout.cpp" -o "$work/run/test_rollout"
"${pin[@]}" "$work/run/test_rollout"
for part in generate dev holdout bare; do
 "${pin[@]}" python3 "$here/benchmark.py" "$work/official/tools" "$work/run" "$part"
done
python3 "$here/analyze.py" "$work/run/holdout.csv" > "$work/run/holdout-paired.json"
# Compare end-to-end time separately under the same compiler settings.
{ printf '#pragma GCC optimize("O3")\n'; cat "$here/incumbent.cpp"; } > "$work/run/prior_pragma.cpp"
g++ -std=c++23 "$work/run/prior_pragma.cpp" -o "$work/run/prior_pragma"
g++ -std=c++23 -O3 "$here/two_generation.cpp" -o "$work/run/candidate_O3"
"${pin[@]}" python3 -B "$here/compile_diagnostic.py" "$work/official/tools/target/release/tester" "$work/run"
