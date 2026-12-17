#!/usr/bin/env bash
set -euo pipefail
gen=$(realpath "${1:?gen}"); vis=$(realpath "${2:?vis}"); cpu=${CPU:-0}
cd "$(dirname "$0")"
sha256sum -c FILES.sha256 --quiet
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp dev/prefix/{seeds.txt,manifest.json} "$work/"
(cd "$work"; "$gen" seeds.txt)
python3 - "$work" <<'PY'
import sys
from pathlib import Path
p=Path(sys.argv[1]); s=Path('src/room_pilot.cpp').read_text()
a='static void room_run('; b='    std::vector<std::vector<Bundle>> offers;'
assert s.count(a)==s.count(b)==1
(p/'solver.cpp').write_text(s.replace(a,Path('src/room_soft.inc').read_text()+'\n'+a).replace(b,'    room_soft23(begin,stop,start,t,C,room,city,available,crop,adj,answer);\n    return;\n'+b))
PY
g++ -std=gnu++23 -DAHC023_ROOM_AUDIT "$work/solver.cpp" -o "$work/solver"
for mode in 0 1 2 3; do
  printf '#!/bin/sh\nROOM_STOCK_PILOT=%s exec "%s/solver" "$@"\n' "$mode" "$work" >"$work/m$mode"
  chmod +x "$work/m$mode"
done
python3 tests/bench.py "$vis" "$work" "$work/result.csv" old="$work/m0" seq="$work/m1" opt="$work/m2" shadow="$work/m3" --cpu "$cpu" --scoring fixed
python3 - "$work/result.csv" <<'PY'
import csv,sys
def f(p): return {(r['file'],r['arm']):(r['score'],r['output_sha']) for r in csv.DictReader(open(p))}
assert f(sys.argv[1])==f('results/soft-prefix.csv')
print('48/48 score and output SHA match')
PY
