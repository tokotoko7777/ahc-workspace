#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
[[ $# -eq 1 ]] || { echo "usage: $0 /absolute/path/to/ahc030-factor-constraint-dense-fixed" >&2; exit 2; }
BASE=$(realpath "$1")
mkdir -p run bin
cp "$BASE/formal_baseline.cpp" run/formal_baseline.cpp
cp "$BASE/frozen/strong.cpp" run/live-strong.cpp
cp "$BASE/stage/factor.inc" run/factor.inc
tar -xzf "$BASE/evidence/tapes.tar.gz" -C run
for mode in audit test; do
 "${CXX:-g++}" -std=c++23 -Wno-subobject-linkage -I run "stage/predict_$mode.cpp" -o "bin/predict-$mode"
done
bin/predict-test
t=(run/tape-factor-natural run/tape-factor-high12 run/tape-factor-high18)
for bound in 30000 50000; do
 python3 stage/predict_measure.py "run/predict-$((bound / 1000))k.tsv" "${t[@]}" --bound "$bound"
done
for mode in 1 2; do
 python3 stage/skip_build.py --mode "$mode" --out "run/skip-$mode.cpp"
 "${CXX:-g++}" -std=c++23 -Wno-subobject-linkage -fsyntax-only "run/skip-$mode.cpp"
done
python3 - <<'PY'
from pathlib import Path
import csv,gzip
for b in (30,50):
 n=f'predict-{b}k.tsv'
 with gzip.open('evidence/'+n+'.gz','rt') as f:r=list(csv.DictReader(f,delimiter='\t'))
 with open('run/'+n) as f:q=list(csv.DictReader(f,delimiter='\t'))
 k=[x for x in r[0] if not x.endswith('_us')]
 assert len(r)==len(q)==533
 assert [[x[a] for a in k] for x in r]==[[x[a] for a in k] for x in q]
print('exact trace rows 1066')
PY
