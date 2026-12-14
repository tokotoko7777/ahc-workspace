#!/usr/bin/env bash
# Usage: bash reproduce.sh <tools target/release> <ahc-workspace checkout> <out> dev|holdout|standalone|test
set -euo pipefail
src="$(cd "$(dirname "$0")" && pwd)"
tools="$(realpath "$1")"
checkout="$(realpath "$2")"
mkdir -p "$3"
out="$(realpath "$3")"
suite="$4"
cpu=()
if [ -n "${CPU:-}" ]; then cpu=(--cpu "$CPU"); fi
if [ "$suite" = test ]; then
    g++ -std=c++23 "$src/dynamic_paths_test.cpp" -o "$out/test"
    "$out/test"
    exit
fi
case "$suite" in dev|holdout|standalone);; *) echo "unknown suite" >&2;exit 1;; esac
seeds="$src/$suite-seeds.txt"
mkdir -p "$out/archive"
"$tools/gen" "$seeds" --dir "$out/in"
g++ -std=c++23 -O3 "$src/score_oracle.cpp" -o "$out/oracle"
if [ "$suite" = standalone ]; then
    g++ -std=c++23 "$src/sampled_paths.cpp" -o "$out/submit"
    arms=(--arm "submit=$out/submit")
else
    pin=6078ab465ffd5a225a464187bd443e4b62fcd38b
    git -C "$checkout" archive "$pin" problems/ahc017/main.cpp library/sparse-group-conflicts.hpp \
        scripts/bundle.py LICENSE | tar xf - -C "$out/archive"
    (cd "$out/archive" && python3 scripts/bundle.py problems/ahc017/main.cpp -o "$out/archive.cpp")
    g++ -std=c++23 -O3 "$out/archive.cpp" -o "$out/archive-solver"
    g++ -std=c++23 -DAHC017_MODE=1 -DAHC017_DIAG "$src/sampled_paths.cpp" -o "$out/proxy"
    g++ -std=c++23 -DAHC017_DIAG "$src/sampled_paths.cpp" -o "$out/sampled"
    arms=(--arm "archive=$out/archive-solver" --arm "proxy=$out/proxy" --arm "sampled=$out/sampled")
fi
python3 "$src/compare.py" "${cpu[@]}" --audit-workers 3 --vis "$tools/vis" --oracle "$out/oracle" \
    --seeds "$seeds" --inputs "$out/in" --outputs "$out/answers" --out "$out/$suite.csv" "${arms[@]}"

