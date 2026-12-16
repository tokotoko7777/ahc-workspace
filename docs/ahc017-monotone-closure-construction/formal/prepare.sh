#!/usr/bin/env bash
# Requires the acceptance flag to come from the frozen heldout/stress result.
set -euo pipefail
p="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath "$1")"
official="$(realpath "$2")"
gen="$(realpath "$3")"
root="$(realpath "$4")"
test -f "$work/FROZEN_GATE_PASS"
cmp "$work/FROZEN_GATE_PASS" "$work/FROZEN_SOURCE_AND_BUILD.txt"
python3 - "$work/GATE.json" "$work/FROZEN_SOURCE_AND_BUILD.txt" <<'PYGATE'
import hashlib,json,sys
from pathlib import Path
g,b=map(Path,sys.argv[1:])
d=json.loads(g.read_text())
assert d['passed'] and all(d['rules'].values())
assert d['source_build_manifest_sha']==hashlib.sha256(b.read_bytes()).hexdigest()
PYGATE
test -f "$official/tools.zip" && test -f "$official/seeds"
if [[ ! -s "$official/archive.zip" ]]; then
  curl -fsSL --connect-timeout 12 --max-time 90 --retry 2 https://huggingface.co/datasets/SakanaAI/ALE-Bench/resolve/main/ahc017.zip -o "$official/archive.zip.part"
  echo "d0df8fa1417278e9651668acc68d3e015497d1da6b5f2ebe599be27be07efa5d  $official/archive.zip.part" | sha256sum -c -
  mv "$official/archive.zip.part" "$official/archive.zip"
fi
if [[ ! -s "$official/ranks" ]]; then
  curl -fsSL --connect-timeout 12 --max-time 90 --retry 2 https://atcoder.jp/contests/ahc017/results/json -o "$official/ranks.part"
  echo "2bca4e5a454c7333ef61b4fe1ccf8a95c4c0725f48e67aa0b7e3595aa16fc8f3  $official/ranks.part" | sha256sum -c -
  mv "$official/ranks.part" "$official/ranks"
fi
test -d "$work/original" || "$gen" "$official/seeds" -d "$work/original"
python3 "$p/audit_preflight.py" "$official" "$work/original" "$work/preflight"
cmp "$work/preflight/identity.json" "$p/official-identity.json"
python3 "$p/read_pinned_candidate.py" "$root" "$work/scored-pinned"
