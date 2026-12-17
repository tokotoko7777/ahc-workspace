#!/usr/bin/env bash
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
test "$#" = 1
out=$(realpath -- "$1")
test -d "$out" && [ -z "$(find "$out" -mindepth 1 -print -quit)" ]
cd "$here"
sha256sum -c FREEZE.SHA256
export PYTHONDONTWRITEBYTECODE=1 LC_ALL=C
python3 src/qa.py FIXTURES.json "$out/artificial_old.in"
g++ -std=gnu++23 src/old_fixed.cpp -o "$out/old_fixed"
"$out/old_fixed" <"$out/artificial_old.in" >"$out/OLD.jsonl"
python3 src/qa.py FIXTURES.json "$out/OLD.jsonl" "$out/QA.json"
