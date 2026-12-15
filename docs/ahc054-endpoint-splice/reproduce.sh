#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
mode=${1:?check | source | fixed | held | formal}
if [[ "$mode" == check ]];then cd "$here";sha256sum -c SHA256SUMS;exit;fi
if [[ "$mode" == source ]];then
  mkdir -p "${2:?WORK}";out=$(realpath "$2")
  cp "$here/"{incumbent.cpp,make.py,splice.inc,residual.inc,maturity.inc,guard.inc,multi_guard.inc} "$out/"
  python3 -B "$out/make.py";cmp "$out/candidate.cpp" "$here/candidate.cpp";exit
fi
tools=$(realpath "${2:?official directory containing compiled gen and tester directly}")
mkdir -p "${3:?WORK}";out=$(realpath "$3")
a=$(realpath "${4:?OFFICIAL with official-seeds.txt and formal sources}")
gxx=${CXX:-g++}
gen(){
 local s="$1"
 python3 -B "$here/generate.py" "$tools/gen" "$a/official-seeds.txt" "$out/$s" "$s" "${@:2}"
 cmp "$out/$s/meta.csv" "$here/seeds/$s.csv"
}
build(){
 local output="$1" source="$2";shift 2
 "$gxx" -std=gnu++23 "$here/$source.cpp" "$@" -o "$out/$output"
}
pin=()
[[ -z "${AHC054_CPU:-}" ]] || pin=(taskset -c "$AHC054_CPU")
if [[ "$mode" = fixed ]];then
  gen dev
  build test test
  build test_maturity test_maturity
  x=();for v in {0000..0011};do x+=("$out/dev/in/$v.txt");done
  "${pin[@]}" "$out/test" "${x[@]}" | tee "$out/test.txt"
  "${pin[@]}" "$out/test_maturity" "${x[@]}" | tee "$out/test-maturity.txt"
elif [[ "$mode" = held ]];then
  build old incumbent
  build extra candidate -DAHC054_SPLICE_STATS=1 -DAHC054_SPLICE=0 -DAHC054_MATURE=0 -DAHC054_GUARD=0 -DAHC054_EPOCHS=42
  build more candidate -DAHC054_SPLICE_STATS=1 -DAHC054_SPLICE=0 -DAHC054_MATURE=0 -DAHC054_GUARD=0 -DAHC054_WORK=52
  build challenger candidate -DAHC054_SPLICE_STATS=1
  build replay replay
  for s in hold extra stress;do
    gen "$s" --batch 3
    "${pin[@]}" python3 -B "$here/measure.py" "$tools/tester" "$out/replay" "$out/$s/in" "$out/$s/meta.csv" "$out/$s-0.csv" \
      "old=$out/old" "extra=$out/extra" "more=$out/more" "candidate=$out/challenger"
  done
  python3 -B "$here/gate.py" "$out" | tee "$out/gate.json"
elif [[ "$mode" = formal ]];then
  pri=$(realpath "${5:?previous formal folder, with ordered.csv and summary.json or cases.csv and frozen-run.json}")
  cpus=${6:?CPU ids with comma separators}
  build candidate candidate
  build replay replay
  "$tools/gen" "$a/official-seeds.txt" -d "$out/original"
  python3 -B "$here/restore_prior.py" "$pri" "$out/prior"
  bash "$here/formal.sh" "$tools" "$a" "$out/original" "$out/prior" "$out/candidate" "$out/replay" "$out/formal" "$cpus"
else echo "unknown mode $mode" >&2;exit 2;fi
