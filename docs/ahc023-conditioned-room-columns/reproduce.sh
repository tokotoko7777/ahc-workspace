#!/usr/bin/env bash
set -euo pipefail
gen=$(realpath "${1:?gen}")
vis=$(realpath "${2:?vis}")
cpu=${3:-0}
cd "$(dirname "$0")"
sha256sum -c FILES.sha256 --quiet
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for q in dev2 prefix; do
    mkdir -p "$work/$q"
    cp "dev/$q"/{seeds.txt,manifest.json} "$work/$q/"
    (cd "$work/$q"; "$gen" seeds.txt)
done
for solver in graph-lazy parent-longtail columns_fast_timed_opt columns_late_timed_opt columns_late_timed_shadow; do
    g++ -std=gnu++23 -DAHC023_ROOM_AUDIT "src/$solver.cpp" -o "$work/$solver"
done
python3 tests/bench.py "$vis" "$work/dev2" "$work/dev2.csv" \
    longtail="$work/parent-longtail" graph="$work/graph-lazy" early="$work/columns_fast_timed_opt" \
    late="$work/columns_late_timed_opt" shadow="$work/columns_late_timed_shadow" --cpu "$cpu"
python3 - "$work/dev2.csv" <<'PY'
import csv,sys,collections
g=collections.defaultdict(list)
for row in csv.DictReader(open(sys.argv[1])):g[row['arm']].append(row)
assert len(g)==5 and all(len(v)==24 for v in g.values())
for arm,v in g.items():print(arm,sum(int(r['score']) for r in v),max(float(r['wall_s']) for r in v))
PY
