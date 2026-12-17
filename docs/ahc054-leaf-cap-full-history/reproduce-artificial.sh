#!/usr/bin/env bash
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
test "$#" = 1
out=$(realpath -- "$1")
test -d "$out" && [ -z "$(find "$out" -mindepth 1 -print -quit)" ]
(cd "$here"; sha256sum -c FREEZE.SHA256)
export PYTHONDONTWRITEBYTECODE=1 LC_ALL=C
exec python3 "$here/src/run.py" "$out"
