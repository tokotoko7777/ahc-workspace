#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
mode=${1:?check / source / fixed / held / formal}
if [[ "$mode" == check ]]; then cd "$here"; sha256sum -c SHA256SUMS; exit; fi
if [[ "$mode" == source ]]; then
  mkdir -p "${2:?WORK}"
  out=$(realpath "$2")
  cp "$here/"{*.inc,incumbent.cpp,make_candidate.py,add_*.py,freeze_config.py} "$out/"
  cd "$out"
  for py in make_candidate add_two_tape add_synthesis add_window add_gap add_transfer add_service freeze_config; do python3 -B "$py.py"; done
  cmp candidate.cpp "$here/candidate.cpp"
  exit
fi
tools=$(realpath "${2:?directory containing official gen and vis}")
mkdir -p "${3:?working directory outside the pack}"
out=$(realpath "$3")
gxx=${CXX:-g++}
gen="$tools/gen"
vis="$tools/vis"
generate(){ python3 -B "$here/gen_cases.py" "$gen" "$out/$1" "$2" "$3"; cmp "$out/$1/meta.csv" "$here/seeds/$1.csv"; }
build(){ local name="$1" source="$2"; shift 2; "$gxx" -std=gnu++23 "$here/$source.cpp" "$@" -o "$out/$name"; }
if [[ "$mode" == fixed ]]; then
  generate fixed 7482295701 12
  for unit in unit_trace unit_structure unit_gap unit_service fixed_links; do
    args=()
    [[ "$unit" != fixed_links ]] || args+=(-DAHC066_LINK=0)
    build "$unit" "$unit" "${args[@]}"
    for f in "$out/fixed/in/"*.txt; do "$out/$unit" <"$f"; done | tee "$out/$unit.txt"
  done
elif [[ "$mode" == held ]]; then
  generate hold 7482294501 48
  generate extra 7482295101 32
  build old incumbent
  build immediate incumbent -DAHC066_DELAY=0
  build equaltime candidate -DAHC066_WINDOW=0
  build link candidate -DAHC066_WINDOW=0 -DAHC066_SEMANTIC=0
  build candidate candidate
  pin=()
  if [[ -n "${AHC066_TEST_CPU:-}" ]]; then pin=(taskset -c "$AHC066_TEST_CPU"); fi
  for split in hold extra; do
    "${pin[@]}" python3 -B "$here/measure.py" "$vis" "$out/$split/in" "$out/$split/meta.csv" "$out/$split-0.csv" \
      "old=$out/old" "immediate=$out/immediate" "link=$out/link" "equaltime=$out/equaltime" "candidate=$out/candidate"
  done
  python3 -B "$here/check_gate.py" "$out"
elif [[ "$mode" == formal ]]; then
  official=$(realpath "${4:?OFFICIAL directory containing seeds inputs scores ranks}")
  prior510=$(realpath "${5:?directory of previous 510ms official_*.csv}")
  prior840=$(realpath "${6:?directory of previous formal full-*.csv}")
  cpus=${7:?available CPU numbers separated by spaces}
  build candidate candidate
  "$gen" "$official/seeds" --dir "$out/original"
  bash "$here/formal_worker.sh" "$vis" "$out/original" "$official/inputs" "$out/formal-new" "$out/candidate" "$cpus"
  python3 -B "$here/compare_official.py" "$official" "$out/original" "$prior510" "$prior840" "$out/common" "$out/formal-new"
else
  printf 'Unknown mode: %s\n' "$mode" >&2; exit 2
fi
