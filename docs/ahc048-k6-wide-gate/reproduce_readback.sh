#!/usr/bin/env bash
set -euo pipefail
dir="$(cd "$(dirname "$0")" && pwd)"
test $# = 1
out="$(realpath -m "$1")"
test ! -e "$out"
mkdir -p "$out"/{frozen,measured}
cd "$dir"
export PYTHONDONTWRITEBYTECODE=1
sha256sum -c --quiet SHA256SUMS
tar -xJf evidence/frozen-new-gen.tar.xz -C "$out/frozen"
cp evidence/frozen/{selected.csv,generated.csv} "$out/frozen/"
tar -xJf evidence/raw-scoring-and-clocks.tar.xz -C "$out/measured"
cp evidence/summary.json "$out/measured/"
python3 tools/readback_wide.py "$out/frozen" "$out/measured"
python3 tools/reconstruct_summary.py "$out/frozen" "$out/measured" "$out/rebuilt" >"$out/rebuild.log"
for n in positive-compare.csv off-variance.csv;do cmp "evidence/$n" "$out/rebuilt/$n";done
python3 - evidence/summary.json "$out/rebuilt/summary.json" <<'PY'
import json,sys
from pathlib import Path
a,b=map(Path,sys.argv[1:])
x,y=[json.loads(k.read_bytes()) for k in (a,b)]
for z in (x,y):z.pop('maxrss_kib_children_including_judges',None)
assert x==y
print('All aggregate gates and clock proofs reproduced; recorded process RSS intentionally not reconstructed.')
PY
cp "$out/rebuilt/positive-compare.csv" "$out/measured/"
python3 tools/wide_metrics.py "$out/measured" "$out/measured/wide-metrics.json" >"$out/subgroup.log"
cmp evidence/wide-metrics.json "$out/measured/wide-metrics.json"
python3 tools/render_report.py "$out/measured" >"$out/RESULTS.md"
cmp evidence/RESULTS.md "$out/RESULTS.md"
