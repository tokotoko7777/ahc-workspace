#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
sha256sum --strict -c SHA256SUMS >&2
python3 -B src/qa_curtain.py
