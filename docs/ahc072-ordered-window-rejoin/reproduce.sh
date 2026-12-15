#!/usr/bin/env bash
set -euo pipefail
p="$(cd "$(dirname "$0")" && pwd)"
tools="$(realpath "$1")"; a="$(realpath "$2")"; w="$(realpath -m "$3")"
mode="${4:---local}"; cpus="${5:-0}"; cxx="${CXX:-g++}"
if [[ "$w" = "$p" || "$w" = "$p/"* ]];then exit 2;fi
mkdir -p "$w"
(cd "$p" && sha256sum -c results/frozen.sha256)
"$cxx" -std=gnu++23 "$p/candidate.cpp" -o "$w/candidate"
"$cxx" -std=gnu++23 -DBUDGET_MS=1450 "$p/incumbent.cpp" -o "$w/control"
if [[ "$mode" == --formal ]]; then
  test "$#" -eq 6
  old="$(realpath "$6")"
  mkdir -p "$w/original"
  "$tools/gen" "$a/seeds" --dir "$w/original" --verbose > "$w/original-meta.csv"
  diff -u "$a/inputs" "$w/original-meta.csv"
  bash "$p/formal_worker.sh" "$tools/vis" "$w/original" "$a/inputs" "$w/formal" "$w/control" "$w/candidate" "$cpus"
  python3 -B "$p/audit.py" "$a" "$w/original" "$old" "$w/formal" "$w/audit"
  exit
fi
test "$mode" = --local
d=(-DCONSTRUCT=0 -DPATCH_MODE=0 -DSTAGE_MIX=0 -DWINDOW_CACHE=0 -DFRONT_REPEAT=1 -DPATCH_FRONT_PCT=74)
"$cxx" -std=gnu++23 "${d[@]}" "$p/candidate.cpp" -o "$w/extra"
"$cxx" -std=gnu++23 -DPATCH_MODE=3 "$p/kernel_test.cpp" -o "$w/test"
"$cxx" -std=gnu++23 "$p/test_advanced.cpp" -o "$w/advanced"
"$w/test"
"$w/advanced"
for s in held stress;do
  python3 -B "$p/generate.py" "$tools" "$a/seeds" "$w/$s" "$s"
  diff -u "$p/seeds/$s.csv" "$w/$s/meta.csv"
  bash "$p/paired.sh" "$tools/vis" "$w/$s" "$w/$s-paired" "$cpus" "old=$w/control" "extra=$w/extra" "candidate=$w/candidate"
done
python3 -B "$p/gate.py" "$w/held-paired/pair.csv" "$w/stress-paired/pair.csv" > "$w/gate.json"
