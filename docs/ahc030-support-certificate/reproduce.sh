#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
export PYTHONDONTWRITEBYTECODE=1
cd "$here"
python3 src/synthetic.py
case "${1:-small}" in
  small) ;;
  fixed)
    test $# = 2
    python3 src/evaluate_tapes.py evidence/frozen "$2"
    cmp evidence/eval/prefixes.jsonl "$2/prefixes.jsonl"
    ;;
  *) echo 'usage: reproduce.sh [small | fixed NEW_OUTPUT_DIR]' >&2; exit 2 ;;
esac
