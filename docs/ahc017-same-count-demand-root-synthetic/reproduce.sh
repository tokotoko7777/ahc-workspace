#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
dest="$1"
test -n "$dest"
mkdir "$dest"
dest="$(cd "$dest" && pwd)"
# This script cannot launch an official case.
unset AHC017_ROOT_STUDY_APPROVED_NATURAL
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 MKL_NUM_THREADS=1
python3 -B "$here/src/make_observer.py" "$here/src/protected.cpp" "$here/src/observer_tail.inc" "$dest/observer.single.cpp"
cp "$here/src/probe.cpp" "$dest/probe.cpp"
(cd "$dest"; g++ -std=c++23 observer.single.cpp -o observer; g++ -std=c++23 probe.cpp -o probe)
python3 -B "$here/src/synthetic.py" "$dest/observer" "$dest/probe" "$dest/run"
for name in SYNTHETIC_CHECKS.json METRIC_QA_ONLY.json; do cmp "$here/evidence/run/$name" "$dest/run/$name"; done
for name in grid seam tight; do
    for f in input.txt snapshot.txt; do cmp "$here/evidence/run/$name/$f" "$dest/run/$name/$f"; done
    for f in roots.json tape.json predict.csv truth.csv predict.work.txt truth.work.txt; do
        cmp "$here/evidence/run/$name/stages/$f" "$dest/run/$name/stages/$f"
    done
done
for f in roots.json tape.json predict.csv truth.csv; do
    cmp "$here/evidence/run/forced_disconnect/$f" "$dest/run/forced_disconnect/$f"
done
test ! -e "$dest/run/two-link-negative/underpowered/predict.csv"
test ! -e "$dest/run/two-link-negative/underpowered/truth.csv"
printf 'Synthetic bytes agree. Binary SHA and its receipts may differ in another build directory.\n'
