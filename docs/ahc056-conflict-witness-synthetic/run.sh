#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
out=./results
if (( $# )); then out=$1; fi
mkdir -p "$out"
out=$(realpath "$out")
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
g++ -std=gnu++23 splice.cpp -o "$tmp/splice"
"$tmp/splice" fixtures.txt "$out/runs.tsv" "$out/programs.txt"
python3 reference.py fixtures.txt "$out/runs.tsv" "$out/programs.txt" "$out" > "$out/check.txt"
cat "$out/check.txt" "$out/oracle.tsv"
