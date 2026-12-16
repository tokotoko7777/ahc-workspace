#!/usr/bin/env bash
set -euo pipefail
home="$(realpath "$1")"
cd "$home"
test -s gate-checks/narrow.json && test -s gate-checks/wide.json
test -s formal-narrow/preflight/identity.json
choice="$(python3 - <<'PY'
import json
from pathlib import Path
z={k:json.loads((Path('gate-checks')/(k+'.json')).read_text()) for k in ('wide','narrow')}
avail=[k for k in ('wide','narrow') if z[k]['passed'] and all(z[k]['rules'].values())]
assert avail,'neither passed'
print(avail[0])
PY
)"
source="$home/frozen-$choice"
formal="$home/formal-$choice"
python3 publication/formal/copy_frozen_gate.py "$source" "gate-checks/$choice.json" "$formal"
if [[ "$choice" == wide ]]; then
  ln -sfn ../formal-narrow/original "$formal/original"
  ln -sfn ../formal-narrow/preflight "$formal/preflight"
  ln -sfn ../formal-narrow/scored-pinned "$formal/scored-pinned"
fi
printf '%s\n' "$choice" > FORMAL_CHOSEN
# Dedicated solver pinning (0–3), dedicated official/independent checker pinning (4–8).
bash publication/formal/run.sh "$formal" official "$source/candidate" official/tools/target/release/vis run/independent 0,1,2,3 4,5,6,7,8
