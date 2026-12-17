#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
if (( $# != 1 )); then echo "Specify an output directory" >&2; exit 2; fi
out=$1
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
g++ -std=gnu++23 coverage.cpp -o "$tmp/coverage"
python3 -B synthetic_tests.py "$tmp/coverage" "$out"
