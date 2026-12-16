#!/usr/bin/env bash
set -euo pipefail
if (( $#<4 ));then
 echo 'usage: reproduce.sh OFFICIAL_BIN OFFICIAL_SEEDS WORK {kernel|fixed-shadow|fixed-arms|cert-fixed|joint-fixed|bound-fixed|dev1|dev2|dev3|dev4|dev5|seed-order|held} [CPU]' >&2;exit 2
fi
o="$(realpath "$1")";seed="$(realpath "$2")";mkdir -p "$3";work="$(realpath "$3")";mode="$4";cpu="${5:-3}"
cd "$(dirname "$0")";mkdir -p "$work"/{bin,results}
build(){
 local n="$1";local f
 case "$n" in
  incumbent|longtail|graph-mode3|graph-lazy|graph-lazy-fixed|backward-regraft-v2) f="parents/$n.cpp";;
  candidate) f=frozen_candidate.cpp;;
  *) f="source/$n.cpp";;
 esac
 g++ -std=gnu++23 "$f" -o "$work/bin/$n"
}
collect(){
 local n="$1";python3 -B cohorts.py "$o/gen" "$seed" "$work" "$n"
 if [[ -f "manifests/$n.json" ]];then cmp "manifests/$n.json" "$work/$n/manifest.json";fi
}
run(){
 local c="$1" name="$2" kind="$3" rep="$4";shift 4
 local opts=()
 for d in "$@";do local a="${d%:*}" f="${d#*:}";build "$f";opts+=("$a=$work/bin/$f");done
 local max=2.0
 if [[ "$kind" == fixed ]];then max=12;fi
 python3 -B bench.py "$o/vis" "$work/$c" "$work/results/$name.csv" "${opts[@]}" --cpu "$cpu" --scoring "$kind" --repeat "$rep" --max-t "$max" --save "$work/results/$name-outputs" --resume
}
case "$mode" in
 kernel)
  for t in harvest_frontier grouped_conflict calendar_upper;do
    g++ -std=gnu++23 "tests/$t.cpp" -o "$work/bin/test-$t"
    taskset -c "$cpu" "$work/bin/test-$t"
    g++ -std=gnu++23 "examples/$t.cpp" -o "$work/bin/example-$t"
    taskset -c "$cpu" "$work/bin/example-$t"
  done ;;
 fixed-shadow)
  collect fixed;run fixed fixed-shadow fixed 1 original:front-0-fixed shadow:front-shadow checked:front-diverse-test ;;
 fixed-arms)
  collect fixed;run fixed fixed-arms fixed 1 original:front-0-fixed same3:front-1-fixed shape3:front-2-fixed repr1:front-3-fixed ;;
 cert-fixed)
  collect fixed;run fixed cert-fixed fixed 2 original:graph-lazy-fixed loop:lazy-cert-fixed bits:lazy-cert-bits-fixed checked:lazy-cert-bits-check ;;
 joint-fixed)
  collect fixed;run fixed joint-fixed fixed 1 verify_order:joint-1-test verify_joint:joint-2-test ;;
 bound-fixed)
  collect fixed;run fixed bound-fixed fixed 1 same:front-1-fixed same_bound:front-bound-1-fixed shape:front-2-fixed shape_bound:front-bound-2-fixed shadow:front-bound-check ;;
 dev1)
  collect dev1;run dev1 dev1 timed 1 incumbent:incumbent longtail:longtail regraft:graph-mode3 lazy:graph-lazy backward:backward-regraft-v2 same3:front-1 shape3:front-2 repr1:front-3 ;;
 dev2)
  collect dev2;run dev2 dev2 timed 1 incumbent:incumbent longtail:longtail regraft:graph-mode3 lazy:graph-lazy lazy_bits:lazy-cert-bits same3:front-bits-1 shape3:front-bits-2 repr1:front-bits-3 joint_order:joint-1 joint_group:joint-2 ;;
 dev3)
  collect dev3;run dev3 dev3 timed 1 incumbent:incumbent longtail:longtail regraft:graph-mode3 lazy:graph-lazy lazy_bits:lazy-cert-bits same3:front-bits-1 shape3:front-bits-2 repr1:front-bits-3 shape_exposure:front-exposure joint_order:joint-1 joint_group:joint-2 ;;
 dev4)
  collect dev4;run dev4 dev4 timed 1 incumbent:incumbent longtail:longtail regraft:graph-mode3 lazy:graph-lazy lazy_bits:lazy-cert-bits same_plain:front-1 shape_plain:front-2 same3:front-bits-1 shape3:front-bits-2 shape_exposure:front-exposure joint_group:joint-2 ;;
 dev5)
  collect dev5;run dev5 dev5 timed 1 incumbent:incumbent longtail:longtail regraft:graph-mode3 lazy:graph-lazy lazy_bits:lazy-cert-bits repr1:front-bits-3 same3:front-bits-1 shape3:front-bits-2 shape_exposure:front-exposure seed_first:seed-first-1 seed_half:seed-first-2 ;;
 seed-order)
  collect trace;run trace seed-order timed 1 longtail:longtail lazy:graph-lazy repr1:front-bits-3 shape3:front-bits-2 seed_first:seed-first-1 seed_half:seed-first-2 ;;
 held)
  python3 -B - <<'PY'
import hashlib,json
from pathlib import Path
z=json.loads(Path("FREEZE.json").read_text())
assert hashlib.sha256(Path("frozen_candidate.cpp").read_bytes()).hexdigest()==z['source_sha']
PY
  refs=($(python3 -c 'import json;print(" ".join(json.load(open("FREEZE.json"))["refs"]))'))
  ar=(candidate:candidate)
  for a in "${refs[@]}";do
   case "$a" in
    regraft) f=graph-mode3;;lazy) f=graph-lazy;;
    same_plain) f=front-1;;repr_plain) f=front-3;;
    same_bits) f=front-bits-1;;shape_bits) f=front-bits-2;;repr_bits) f=front-bits-3;;
    joint_order) f=joint-1;;*) f="$a";;
   esac
   ar+=("$a:$f")
  done
  for d in holdout stress;do collect "$d";run "$d" "$d" timed 1 "${ar[@]}";done
  python3 -B gate.py "$work/results" candidate "${refs[@]}" > "$work/results/GATE_RESULT.json"
  ;;
 *) exit 2;;
esac
