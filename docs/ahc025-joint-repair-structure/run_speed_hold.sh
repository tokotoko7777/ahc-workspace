#!/usr/bin/env bash
set -euo pipefail
test "$#" -ge 6
off="$1";original="$2";root="$3";activation="$4";candidate="$5";incumbent="$6";series="${7:-}"
scripts="$(cd "$(dirname "$0")"&&pwd)"
mkdir -p "$root"
for g in speed-focus speed-natural speed-high;do
 if test ! -d "$root/$g";then
  python3 -B "$scripts/make_cohort.py" "$off/gen" "$original" "$root" "$g" \
    --exclude "$scripts/exclude_prior.txt" --permit-hold "$activation" --series "$series"
 fi
 count=1
 if test "$g" = speed-focus;then count=2;fi
 python3 -B "$scripts/run.py" "$off/tester" "$root/$g" "$root/$g.csv" \
   incumbent="$incumbent" candidate="$candidate" --repeat "$count" --resume --raw "$root/$g-raw"
done
python3 -B "$scripts/speed_gate_result.py" "$root" > "$root/GATE.json"
