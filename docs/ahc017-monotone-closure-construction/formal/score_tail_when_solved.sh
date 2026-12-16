#!/usr/bin/env bash
# Fill otherwise idle former solver cores only after all 2,000 wall measurements are durable.
set -euo pipefail
p="$(cd "$(dirname "$0")" && pwd)"
w="$(realpath "$1")"
vis="$(realpath "$2")"
ind="$(realpath "$3")"
for when in $(seq 1 420);do
  count="$(find "$w/solutions-new" -maxdepth 1 -name '[0-9][0-9][0-9][0-9].json' | wc -l)"
  if [[ "$count" == 2000 ]];then break;fi
  sleep 5
done
test "$count" = 2000
start="$(python3 - "$w/scored-new" <<'PY'
from pathlib import Path
import sys
already=Path(sys.argv[1])
q=next((i for i in range(2000) if not (already/f'{i:04}.json').exists()),2000)
print(min(2000,q+(2000-q)*5//9+8))
PY
)"
echo "Official and independent extra tail (only after solving is complete): $start--1999"
python3 "$p/audit_cases.py" "$vis" "$ind" "$w/original" "$w/solutions-new" "$w/scored-new" --cpu 0,1,2,3 --start "$start" --independent-step 1
