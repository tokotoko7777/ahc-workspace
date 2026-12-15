#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
mode=${1:?check | source | fixed | held | formal}
if [[ "$mode" == check ]];then cd "$here";sha256sum -c SHA256SUMS;exit;fi
if [[ "$mode" == source ]];then
  mkdir -p "${2:?WORK}";out=$(realpath "$2")
  cp "$here/"{incumbent.cpp,sample_search.inc,messages.inc,signatures.inc,costtree.inc,make.py} "$out/"
  python3 -B "$out/make.py";cmp "$out/candidate.cpp" "$here/candidate.cpp";exit
fi
tools=$(realpath "${2:?official tools directory with target/release/gen and tester}")
mkdir -p "${3:?WORK}";out=$(realpath "$3")
official=$(realpath "${4:?OFFICIAL directory with seeds and other original numeric files}")
gxx=${CXX:-g++}
build(){
 local o="$1" s="$2";shift 2
 "$gxx" -std=gnu++23 "$here/$s.cpp" "$@" -o "$out/$o"
}
gen(){
 local s="$1";shift
 python3 -B "$here/generate.py" "$tools" "$official/seeds" "$out/$s" "$s" "$@"
 cmp "$out/$s/meta.csv" "$here/seeds/$s.csv"
}
pin=()
[[ -z "${AHC030_TEST_CPU:-}" ]] || pin=(taskset -c "$AHC030_TEST_CPU")
if [[ "$mode" == fixed ]];then
  gen dev
  build test test_components -DAHC030_SIGNATURE_NODES=38000 -DAHC030_JOIN_CACHE=1
  "${pin[@]}" "$out/test" | tee "$out/test.txt"
  files=();for f in {0000..0011};do files+=("$out/dev/in/$f.txt");done
  "${pin[@]}" "$out/test" "${files[@]}" | tee "$out/fixed.txt"
elif [[ "$mode" == held ]];then
  build old incumbent
  build extra candidate -DAHC030_COMPONENT_JOIN=0 -DAHC030_EXACT_JOIN_MS=35 -DAHC030_EARLY_DIAG=1
  build candidate candidate -DAHC030_EARLY_DIAG=1
  for s in held-a held-b stress;do
    gen "$s" --round 2 --exclude "$here/seeds/dev.csv" --exclude "$here/seeds/pilot.csv" --exclude "$here/seeds/stress-dev.csv" \
      --exclude "$here/seeds/first-gate/held-a.csv" --exclude "$here/seeds/first-gate/held-b.csv" --exclude "$here/seeds/first-gate/stress.csv"
    strict=();[[ "$s" != stress ]] || strict=(--strict)
    "${pin[@]}" python3 -B "$here/measure.py" "$tools" "$out/$s/in" "$out/$s/meta.csv" "$out/$s-0.csv" "old=$out/old" "extra=$out/extra" "candidate=$out/candidate" "${strict[@]}"
  done
  python3 -B "$here/gate.py" "$out" | tee "$out/gate.json"
elif [[ "$mode" == formal ]];then
  prior=$(realpath "${5:?PRIOR directory of previous full official cases-*.csv}")
  cpus=${6:?available CPU IDs separated by spaces}
  build candidate candidate
  mkdir -p "$out/original"
  (cd "$out/original"; "$tools/target/release/gen" "$official/seeds" --verbose >generated.csv)
  diff -u <(tr -d '\r' < "$official/inputs") <(tr -d '\r' < "$out/original/generated.csv")
  bash "$here/formal_worker.sh" "$tools" "$out/original/in" "$official/inputs" "$out/formal" "$out/candidate" "$cpus"
  python3 -B "$here/audit.py" "$official" "$out/original/in" "$prior" "$out/authentic" --new "$out/formal"
else
  echo "Unrecognized mode: $mode" >&2;exit 2
fi
