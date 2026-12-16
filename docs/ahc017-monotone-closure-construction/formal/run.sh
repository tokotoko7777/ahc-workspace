#!/usr/bin/env bash
set -euo pipefail
p="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath "$1")"
oldofficial="$(realpath "$2")"
solver="$(realpath "$3")"
vis="$(realpath "$4")"
ind="$(realpath "$5")"
sc="$6"
jc="$(if [[ "$#" -ge 7 ]]; then printf %s "$7"; fi)"
sha256sum -c "$work/FROZEN_SOURCE_AND_BUILD.txt"
cmp "$work/FROZEN_GATE_PASS" "$work/FROZEN_SOURCE_AND_BUILD.txt"
python3 - "$work/GATE.json" "$work/FROZEN_SOURCE_AND_BUILD.txt" <<'PYGATE'
import hashlib,json,sys
from pathlib import Path
g,b=map(Path,sys.argv[1:])
d=json.loads(g.read_text())
assert d['passed'] and all(d['rules'].values())
assert d['source_build_manifest_sha']==hashlib.sha256(b.read_bytes()).hexdigest()
PYGATE
test -s "$work/preflight/identity.json"
if [[ -n "$jc" ]]; then
  python3 -c 'import sys; a,b=[set(map(int,x.split(","))) for x in sys.argv[1:]]; assert not a&b' "$sc" "$jc"
  python3 "$p/solve_batch.py" "$solver" "$work/original" "$work/solutions-new" --cpu "$sc" &
  solve_id=$!
  trap 'kill "$solve_id" "$judge_id" 2>/dev/null || true' EXIT
  python3 "$p/audit_cases.py" "$vis" "$ind" "$work/original" "$work/solutions-new" "$work/scored-new" --cpu "$jc" --independent-step 1 --wait &
  judge_id=$!
  wait "$solve_id"
  wait "$judge_id"
  trap - EXIT
else
  python3 "$p/solve_batch.py" "$solver" "$work/original" "$work/solutions-new" --cpu "$sc"
  python3 "$p/audit_cases.py" "$vis" "$ind" "$work/original" "$work/solutions-new" "$work/scored-new" --cpu "$sc" --independent-step 1
fi
ln -sfn "$ind" "$(dirname "$oldofficial")/independent"
python3 "$p/combine.py" "$oldofficial" "$work/original" "$work/summary" "pinned=$work/scored-pinned" "new=$work/scored-new"
