#!/usr/bin/env bash
set -euo pipefail
p="$(cd "$(dirname "$0")" && pwd)"
t="$(realpath "$1")"; o="$(realpath "$2")"; w="$(realpath -m "$3")"
mode="${4:---local}"; cpu="${5:-0}"; cxx="${CXX:-g++}"
if [[ "$w" = "$p" || "$w" = "$p/"* ]];then exit 2;fi
mkdir -p "$w"
(cd "$p" && sha256sum -c results/frozen.sha256)
"$cxx" -std=gnu++23 "$p/candidate.cpp" -o "$w/candidate"
"$cxx" -std=gnu++23 "$p/incumbent.cpp" -o "$w/incumbent"
if [[ "$mode" == --formal ]]; then
    test "$#" -eq 6
    old="$(realpath "$6")"
    mkdir -p "$w/original"
    (cd "$w/original" && "$t/target/release/gen" "$o/seeds")
    bash "$p/start-formal.sh" "$t" "$o" "$w/original/in" "$old" "$w" "$cpu" "$w/formal"
    exit
fi
test "$mode" == --local
d=(-DAHC025_CERT_DIAGNOSTICS -DAHC025_CHAIN_DIAGNOSTICS=1)
m=(-DAHC025_ONLINE=0 -DAHC025_SEARCH_MORE=4 -DAHC025_CHAIN_DEPTH=5)
"$cxx" -std=gnu++23 "${d[@]}" "$p/incumbent.cpp" -o "$w/old-diag"
"$cxx" -std=gnu++23 "${d[@]}" "$p/candidate.cpp" -o "$w/model"
"$cxx" -std=gnu++23 "${m[@]}" "${d[@]}" "$p/candidate.cpp" -o "$w/oldmore"
"$cxx" -std=gnu++23 "${m[@]}" "$p/candidate.cpp" -o "$w/more-clean"
"$cxx" -std=gnu++23 -DAHC025_ONLINE=0 -DAHC025_DIRECT=3 "${d[@]}" "$p/candidate.cpp" -o "$w/direct"
"$cxx" -std=gnu++23 -DAHC025_DIRECT=3 "${d[@]}" "$p/candidate.cpp" -o "$w/both"
"$cxx" -std=gnu++23 "$p/fixed.cpp" -o "$w/fixed"
"$cxx" -std=gnu++23 "$p/test_kernel.cpp" -o "$w/test"
"$w/test"
for s in dev pilot held stress traces; do
  python3 -B "$p/generate.py" "$t" "$o/seeds" "$w/$s" "$s"
  diff -u "$p/seeds/$s.csv" "$w/$s/meta.csv"
done
for s in dev pilot; do
  taskset -c "$cpu" python3 -B "$p/measure.py" "$t" "$w/$s/in" "$w/$s/meta.csv" "$w/$s.csv" "old=$w/old-diag" "model=$w/model" "direct=$w/direct" "both=$w/both" "more=$w/oldmore" --diagnostics
done
s=held
taskset -c "$cpu" python3 -B "$p/measure.py" "$t" "$w/$s/in" "$w/$s/meta.csv" "$w/$s.csv" "old=$w/old-diag" "more=$w/oldmore" "model=$w/model" --diagnostics
s=stress
taskset -c "$cpu" python3 -B "$p/measure.py" "$t" "$w/$s/in" "$w/$s/meta.csv" "$w/$s.csv" "old=$w/incumbent" "more=$w/more-clean" "model=$w/candidate" --strict
python3 -B "$p/gate.py" "$w/held.csv" "$w/stress.csv" > "$w/gate.json"
taskset -c "$cpu" python3 -B "$p/trace.py" "$t" "$w/traces" "$w/old-diag" "$w/trace.txt"
for mode in 0 1 1 0;do taskset -c "$cpu" "$w/fixed" "$mode" 8 < "$w/trace.txt";done
