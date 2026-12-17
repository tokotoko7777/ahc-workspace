#!/usr/bin/env bash
set -euo pipefail
# Argument is a NEW empty output directory. No input or scorer is accepted.
# Coordinate CPU use in your own environment. The original run used the shared
# research lock and CPU8; this portable entry does not create any lock.
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
test "$#" = 1
out=$(realpath -- "$1")
test -d "$out" && [ -z "$(find "$out" -mindepth 1 -print -quit)" ]
(cd "$here"; sha256sum -c FREEZE.SHA256)
export PYTHONDONTWRITEBYTECODE=1
export LC_ALL=C
exec python3 "$here/src/run.py" "$out"
