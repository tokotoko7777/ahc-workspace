#!/usr/bin/env bash
set -euo pipefail
src="$(cd -- "$(dirname -- "$0")" && pwd)"
tools="$(realpath "$1")"; out="$(realpath -m "$2")"; mode="${3:---local}"
if [[ "$out" = "$src" || "$out" = "$src/"* ]]; then
  printf '%s\n' 'Choose a work directory outside the publication tree.' >&2
  exit 2
fi
mkdir -p "$out"
cxx="${CXX:-g++}"
gen="$tools/gen"; vis="$tools/vis"
test -x "$gen" && test -x "$vis"
"$cxx" -std=gnu++23 "$src/candidate.cpp" -o "$out/candidate"
"$cxx" -std=gnu++23 -DMIX_KIND=0 -DMIX_FRESH_CONTROL=1 "$src/candidate.cpp" -o "$out/control"
if [[ "$mode" == --formal ]]; then
  test "$#" -eq 5
  ar="$(realpath "$4")"; cpus="$5"
  mkdir -p "$out/original"
  "$gen" "$ar/seeds" --dir "$out/original" --verbose > "$out/generated.csv"
  diff -u "$ar/inputs" "$out/generated.csv"
  bash "$src/formal_worker.sh" "$vis" "$out/original" "$out/generated.csv" "$out/formal" "$out/control" "$out/candidate" "$cpus"
  python3 -B "$src/revisit_audit.py" "$ar" "$out/original" "$src/prior-audit" "$out/formal" "$out/audit"
  exit
fi
test "$mode" = --local
"$cxx" -std=gnu++23 "$src/incumbent.cpp" -o "$out/incumbent"
"$cxx" -std=gnu++23 -DMIX_KIND=0 "$src/candidate.cpp" -o "$out/morereorder"
"$cxx" -std=gnu++23 -DMIX_KIND=1 "$src/candidate.cpp" -o "$out/pops"
"$cxx" -std=gnu++23 -DMIX_KIND=2 "$src/candidate.cpp" -o "$out/split"
"$cxx" -std=gnu++23 -DMIX_KIND=3 "$src/candidate.cpp" -o "$out/partial"
"$cxx" -std=gnu++23 "$src/mixed_unit.cpp" -o "$out/mixedUnit"
"$cxx" -std=gnu++23 "$src/fixed_windows.cpp" -o "$out/fixedWindows"
"$out/mixedUnit" > "$out/mixed-unit.txt"
for s in windows finaldev held extra; do
  start="$(awk -F, 'NR==2{print $2}' "$src/$s-seeds.csv")"
  count="$(awk 'END{print NR-1}' "$src/$s-seeds.csv")"
  python3 -B "$src/generate.py" "$gen" "$out/$s" "$start" "$count"
  diff -u "$src/$s-seeds.csv" "$out/$s/meta.csv"
  if [[ "$s" == windows ]]; then
    python3 -B "$src/fixed_windows.py" "$vis" "$out/fixedWindows" "$out/$s/in" "$out/$s/meta.csv" "$out/fixed-windows.csv"
  else
    if [[ "$s" == finaldev ]]; then
      common=( "control=$out/morereorder" "fresh=$out/control" "split=$out/split" "partial=$out/partial" "exact=$out/candidate" )
    else
      common=( "incumbent=$out/incumbent" "control=$out/control" "reorder=$out/morereorder" "split=$out/split" "candidate=$out/candidate" )
    fi
    python3 -B "$src/measure.py" "$vis" "$out/$s/in" "$out/$s/meta.csv" "$out/$s.csv" "${common[@]}"
  fi
done
