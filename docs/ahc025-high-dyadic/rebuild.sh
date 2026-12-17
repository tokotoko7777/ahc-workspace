#!/usr/bin/env bash
# Start in a clean copy of the tracked package.
set -euo pipefail
p="$PWD"
work=${1:-dry-run}
mkdir "$work"
base=$(realpath "$work")
mkdir -p "$base"/extra-research/high/{library,tests}
cp incumbent.cpp "$base"/solver.cpp
cp source/*.py "$base"/extra-research/high/
cp library/*.hpp "$base"/extra-research/high/library/
cp tests/*.cpp "$base"/extra-research/high/tests/
cd "$base"
h=extra-research/high
python3 "$h/make.py"
python3 "$h/scale.py"
python3 "$h/scale.py" --lattice --out "$h/lattice.cpp"
python3 "$h/fast.py"
python3 "$h/mix.py"
python3 "$h/control.py"
python3 "$h/release.py" --arm f1 --out candidate.cpp
python3 "$h/control.py" --fixed cp55 --out oldwork.cpp
cmp candidate.cpp "$p/solver.cpp"
cmp oldwork.cpp "$p/oldwork.cpp"
sha256sum candidate.cpp oldwork.cpp
