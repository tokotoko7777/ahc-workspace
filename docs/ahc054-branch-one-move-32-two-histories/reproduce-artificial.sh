#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
sha256sum --strict -c SHA256SUMS >&2
env PYTHONPATH="$PWD/src/shared" python3 -B src/v2/qa_two_histories.py
