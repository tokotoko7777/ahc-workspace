#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
test $# = 1
out="$(realpath -m "$1")"
test ! -e "$out"
mkdir -p "$out"
cd "$here"
export PYTHONDONTWRITEBYTECODE=1
python3 src/build_single.py "$out/k6_optin_single.cpp"
cmp "$out/k6_optin_single.cpp" evidence/k6_optin_single.cpp
g++ -std=c++23 "$out/k6_optin_single.cpp" -o "$out/k6_optin"
g++ -std=c++23 src/k5_frozen.cpp -o "$out/k5_frozen"
g++ -std=c++23 src/verify_physical.cpp -o "$out/k6_physical"
python3 src/make_partial.py "$out/k6_optin_single.cpp" "$out/partial_single.cpp"
g++ -std=c++23 "$out/partial_single.cpp" -o "$out/k6_partial"
"$out/k6_partial" >"$out/partial_result.txt" 2>"$out/partial_result.err"
cmp evidence/partial_result.txt "$out/partial_result.txt"
python3 src/fixtures.py "$out/fixtures"
cmp evidence/fixtures.csv "$out/fixtures/fixtures.csv"
python3 src/verify_integration.py "$out/fixtures" "$out/k5_frozen" "$out/k6_optin" "$out/k6_physical" "$out/smoke"
cmp evidence/checks.json "$out/smoke/checks.json"
