#!/usr/bin/env bash
set -euo pipefail
p="$(cd "$(dirname "$0")" && pwd)"
t="$(realpath "$1")"; w="$(realpath -m "$2")"; o="$(realpath "$3")"; mode="${4:---local}"
if [[ "$w" = "$p" || "$w" = "$p/"* ]]; then exit 2;fi
mkdir -p "$w"
cxx="${CXX:-g++}"
"$cxx" -std=gnu++23 "$p/candidate.cpp" -o "$w/candidate"
"$cxx" -std=gnu++23 -DAHC022_AMPLITUDE_DESIGN=0 "$p/candidate.cpp" -o "$w/control"
if [[ "$mode" = --formal ]]; then
  test "$#" -eq 5
  cpu="$5"
  "$cxx" -std=gnu++23 "$p/incumbent.cpp" -o "$w/incumbent"
  mkdir -p "$w/original"
  (cd "$w/original" && "$t/target/release/gen" "$o/seeds")
  bash "$p/worker.sh" "$t" "$w/original/in" "$o/inputs" "$w/old" "$cpu" "incumbent=$w/incumbent"
  bash "$p/worker.sh" "$t" "$w/original/in" "$o/inputs" "$w/new" "$cpu" "control=$w/control" "candidate=$w/candidate" --vary-placement
  python3 -B "$p/audit.py" "$o" "$w/original/in" "$w/old" "$w/audit" --run "$w/new"
  exit
fi
test "$mode" = --local
"$cxx" -std=gnu++23 "$p/test_sensor.cpp" -o "$w/test-sensor"
"$cxx" -std=gnu++23 "$p/test_scc.cpp" -o "$w/test-scc"
"$w/test-sensor"
"$w/test-scc"
for s in test-a test-b stress; do
  python3 -B "$p/generate.py" "$t/target/release/gen" "$o/seeds" "$w/$s" "$s"
  diff -u "$p/$s-seeds.csv" "$w/$s/meta.csv"
  args=()
  if [[ "$s" = stress ]]; then args+=( --strict );fi
  python3 -B "$p/measure.py" "$t" "$w/$s/in" "$w/$s/meta.csv" "$w/$s.csv" "control=$w/control" "candidate=$w/candidate" --vary-placement "${args[@]}"
done
