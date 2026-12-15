#!/usr/bin/env bash
set -euo pipefail
p="$(cd "$(dirname "$0")" && pwd)"
t="$(realpath "$1")"; w="$(realpath -m "$2")"; o="$(realpath "$3")"; mode="${4:---local}"
if [[ "$w" = "$p" || "$w" = "$p/"* ]]; then exit 2;fi
mkdir -p "$w"
cxx="${CXX:-g++}"
"$cxx" -std=gnu++23 "$p/candidate.cpp" -o "$w/candidate"
"$cxx" -std=gnu++23 "$p/incumbent.cpp" -o "$w/incumbent"
if [[ "$mode" = --formal ]]; then
  test "$#" -eq 5
  cpu="$5"
  mkdir -p "$w/original"
  (cd "$w/original" && "$t/target/release/gen" "$o/seeds")
  bash "$p/worker.sh" "$t" "$w/original/in" "$o/inputs" "$w/base" "$cpu" "incumbent=$w/incumbent"
  bash "$p/worker.sh" "$t" "$w/original/in" "$o/inputs" "$w/paired" "$cpu" "control=$w/incumbent" "candidate=$w/candidate"
  python3 -B "$p/audit.py" "$o" "$w/original/in" "$w/base" "$w/audit" --new "$w/paired"
  exit
fi
test "$mode" = --local
"$cxx" -std=gnu++23 -DAHC030_POSTERIOR_STATS=1 "$p/candidate.cpp" -o "$w/candidate-diag"
"$cxx" -std=gnu++23 -DAHC030_POSTERIOR_STATS=1 -DAHC030_POSTERIOR_VALUE=0 "$p/candidate.cpp" -o "$w/entropy-diag"
"$cxx" -std=gnu++23 "$p/test_posterior.cpp" -o "$w/test-posterior"
"$w/test-posterior"
for s in held-a held-b stress; do
  python3 -B "$p/generate.py" "$t" "$o/seeds" "$w/$s" "$s"
  diff -u "$p/$s-seeds.csv" "$w/$s/meta.csv"
  if [[ "$s" = stress ]];then
    python3 -B "$p/measure.py" "$t" "$w/$s/in" "$w/$s/meta.csv" "$w/$s.csv" "incumbent=$w/incumbent" "candidate=$w/candidate" --strict
  else
    python3 -B "$p/measure.py" "$t" "$w/$s/in" "$w/$s/meta.csv" "$w/$s.csv" "incumbent=$w/incumbent" "entropy=$w/entropy-diag" "candidate=$w/candidate-diag"
  fi
done
