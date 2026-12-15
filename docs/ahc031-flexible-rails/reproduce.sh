#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
mode=${1:?check | source | fixed | held | formal}
if [[ "$mode" == check ]];then cd "$here";sha256sum -c SHA256SUMS;exit;fi
if [[ "$mode" == source ]];then
  mkdir -p "${2:?WORK}"; out=$(realpath "$2")
  cp "$here/"{incumbent.cpp,make_candidate.py,rails.inc,patch.inc,temporal_pair.inc} "$out/"
  python3 -B "$out/make_candidate.py";cmp "$out/candidate.cpp" "$here/candidate.cpp";exit
fi
tools=$(realpath "${2:?path to official tools directory with target/release/gen and vis}")
mkdir -p "${3:?WORK}";out=$(realpath "$3")
official=$(realpath "${4:?OFFICIAL, at minimum the genuine seeds file}")
gxx=${CXX:-g++}
if [[ "$mode" == fixed ]];then
  python3 -B "$here/gen.py" "$tools" "$official/seeds" "$out/dev" dev
  cmp "$out/dev/meta.csv" "$here/seeds/dev.csv"
  "$gxx" -std=gnu++23 "$here/test_rails.cpp" -o "$out/unit"
  "$out/unit" | tee "$out/unit.txt"
  d=0
  for f in "$out/dev/in/"*.txt;do
    [[ "$d" -lt 12 ]] || break
    "$out/unit" real <"$f"; d=$((d+1))
  done | tee "$out/speed.txt"
elif [[ "$mode" == held ]];then
  "$gxx" -std=gnu++23 -DAHC031_TOTAL_MS=2380 "$here/incumbent.cpp" -o "$out/old"
  "$gxx" -std=gnu++23 -DAHC031_RAIL_STATS -DAHC031_RAILS=14 "$here/candidate.cpp" -o "$out/quotas"
  "$gxx" -std=gnu++23 -DAHC031_RAIL_STATS "$here/candidate.cpp" -o "$out/candidate"
  pin=()
  [[ -z "${AHC031_TEST_CPU:-}" ]] || pin=(taskset -c "$AHC031_TEST_CPU")
  for s in held-a held-b stress;do
    python3 -B "$here/gen.py" "$tools" "$official/seeds" "$out/$s" "$s" --exclude "$here/seeds/dev.csv" --exclude "$here/seeds/harddev.csv" --exclude "$here/seeds/pilot.csv"
    cmp "$out/$s/meta.csv" "$here/seeds/$s.csv"
    "${pin[@]}" python3 -B "$here/measure.py" "$tools" "$out/$s/in" "$out/$s/meta.csv" "$out/$s-0.csv" "old=$out/old" "quotas=$out/quotas" "candidate=$out/candidate"
  done
  python3 -B "$here/gate.py" "$out" | tee "$out/gate.json"
elif [[ "$mode" == formal ]];then
  pri=$(realpath "${5:?PRIOR directory with the official 2000 old and spine comparisons case-*.csv}")
  cpus=${6:?available CPU list separated by spaces}
  "$gxx" -std=gnu++23 -DAHC031_RAIL_STATS "$here/candidate.cpp" -o "$out/candidate"
  mkdir -p "$out/original"
  (cd "$out/original"; "$tools/target/release/gen" "$official/seeds" --verbose > generated.csv)
  diff -u <(tr -d '\r' < "$official/inputs") <(tr -d '\r' < "$out/original/generated.csv")
  bash "$here/formal_worker.sh" "$tools" "$out/original/in" "$official/inputs" "$out/formal" "$out/candidate" "$cpus"
  python3 -B "$here/audit.py" "$official" "$out/original/in" "$pri" "$out/authentic" --new "$out/formal"
else echo "unknown mode $mode" >&2;exit 2;fi
