#!/usr/bin/env bash
set -euo pipefail
p="$(cd "$(dirname "$0")" && pwd)"
t="$(realpath "$1")"; w="$(realpath -m "$2")"; o="$(realpath "$3")"; mode="${4:---local}"
if [[ "$w" = "$p" || "$w" = "$p/"* ]]; then exit 2;fi
mkdir -p "$w"
cxx="${CXX:-g++}"
"$cxx" -std=gnu++23 "$p/candidate.cpp" -o "$w/candidate"
"$cxx" -std=gnu++23 "$p/prune-prior.cpp" -o "$w/prune"
if [[ "$mode" = --formal ]]; then
  test "$#" -eq 5
  cpu="$5"
  "$cxx" -std=gnu++23 -DAHC025_CHAIN_MODE=0 -DAHC025_DOMINANCE=0 "$p/candidate.cpp" -o "$w/control"
  mkdir -p "$w/original"
  (cd "$w/original" && "$t/target/release/gen" "$o/seeds")
  bash "$p/worker.sh" "$t" "$w/original/in" "$o/inputs" "$w/old" "$cpu" "control=$w/control" "prune=$w/prune"
  bash "$p/worker.sh" "$t" "$w/original/in" "$o/inputs" "$w/new" "$cpu" "prune=$w/prune" "candidate=$w/candidate"
  python3 -B "$p/audit.py" "$o" "$w/original/in" "$w/old" "$w/audit" --new "$w/new"
  exit
fi
test "$mode" = --local
"$cxx" -std=gnu++23 -DAHC025_CERT_DIAGNOSTICS "$p/prune-prior.cpp" -o "$w/prune-diag"
"$cxx" -std=gnu++23 -DAHC025_CERT_DIAGNOSTICS -DAHC025_CHAIN_DIAGNOSTICS=1 "$p/candidate.cpp" -o "$w/candidate-diag"
"$cxx" -std=gnu++23 "$p/test_cross.cpp" -o "$w/test-cross"
"$w/test-cross"
for s in held-a held-b edge; do
  python3 -B "$p/generate.py" "$t" "$o/seeds" "$w/$s" "$s"
  diff -u "$p/$s-seeds.csv" "$w/$s/meta.csv"
  if [[ "$s" = edge ]];then
    python3 -B "$p/measure.py" "$t" "$w/$s/in" "$w/$s/meta.csv" "$w/$s.csv" "prune=$w/prune" "candidate=$w/candidate" --strict
  else
    python3 -B "$p/measure.py" "$t" "$w/$s/in" "$w/$s/meta.csv" "$w/$s.csv" "prune=$w/prune-diag" "candidate=$w/candidate-diag" --diagnostics
  fi
done
