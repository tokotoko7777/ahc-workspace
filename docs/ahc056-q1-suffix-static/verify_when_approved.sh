#!/usr/bin/env bash
# Do not start under another participant's matched benchmark. No natural case.
set -euo pipefail
cd -- "$(dirname -- "$0")"
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
python3 -B bundle_offline.py "$dir/offline.cpp"
g++ -std=gnu++23 "$dir/offline.cpp" -o "$dir/q1"
g++ -std=gnu++23 q1_suffix_test.cpp -o "$dir/synthetic"
"$dir/synthetic"
"$dir/q1" --fixture-count fixtures/cluster.in fixtures/cluster.old > "$dir/count.json"
"$dir/q1" --fixture-choose fixtures/cluster.in fixtures/cluster.old "$dir/chosen.out" > "$dir/choose.json"
"$dir/q1" --fixture-choose fixtures/cluster.in "$dir/chosen.out" "$dir/tie.out" > "$dir/tie.json"
"$dir/q1" --fixture-choose fixtures/cluster.in fixtures/cluster.q1 "$dir/equal.out" > "$dir/equal.json"
cmp "$dir/chosen.out" "$dir/tie.out"
cmp fixtures/cluster.q1 "$dir/equal.out"
if "$dir/q1" --fixture-choose fixtures/cluster.in fixtures/cluster.old "$dir/tie.out"; then
    echo "Existing output path was overwritten or accepted" >&2; exit 2
fi
cmp "$dir/chosen.out" "$dir/tie.out"
python3 -B - "$dir" <<'PY'
import json
from pathlib import Path
import sys
d=Path(sys.argv[1])
c=json.loads((d/"count.json").read_text())
a=json.loads((d/"choose.json").read_text())
b=json.loads((d/"tie.json").read_text())
e=json.loads((d/"equal.json").read_text())
assert c["q1_min_C"]==2 and c["old_C_plus_Q"]==4 and c["emitted"] is None
assert a["q1_min_C_plus_Q"]==3 and a["emitted"]=="q1" and a["same_shortest_steps"]==5
assert b["emitted"]==e["emitted"]=="old" and b["old_C_plus_Q"]==3 and not b["strictly_better"]
print("fixture count, strict selection, byte-for-byte old retention, and refused overwrite: OK")
PY
