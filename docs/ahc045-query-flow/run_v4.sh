#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
(
 flock -s 9
 taskset -c 7 bash compile.sh tile tile_shadow >logs/build-v4.log 2>&1
 # Select only the predeclared public scope. Do not read positions or scores.
 mapfile -t chosen < <(python3 - <<'PY'
import json
from pathlib import Path
r=Path('dev/v4_natural70')
z=json.loads((r/'manifest.json').read_text())['rows']
ids=[]
for i,v in enumerate(z):
 with (r/'in'/(v['file']+'.txt')).open() as f:
  n,m,Q,L,W=map(int,f.readline().split());G=list(map(int,f.readline().split()))
 if L<=6 and 5*sum(g-1 for g in G if g>L)>=3*(n-m):ids.append(i)
print(*ids[:12],sep='\n')
PY
 )
 test "${#chosen[@]}" -ge 8
 printf '%s\n' "${chosen[@]}" >checkpoints/v4-natural-ids.txt
 taskset -c 7 python3 tests/flow_run_v3.py q4 v4_natural70 far tile tile_shadow --only "${chosen[@]}" >logs/q4-v4_natural70.log 2>&1
 for s in v4_short v4_large;do
  taskset -c 7 python3 tests/flow_run_v3.py q4 "$s" far tile tile_shadow >"logs/q4-$s.log" 2>&1
 done
) 9>/workspace/shared/ahc-matched-benchmark.lock
