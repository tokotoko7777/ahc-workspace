#!/usr/bin/env bash
set -euo pipefail
h="$(cd "$(dirname "$0")" && pwd)"
w="$(realpath "${1:?work directory}")"; t="$(realpath "${2:?official gen/vis directory}")"
orig="$(realpath "${3:?original seeds file}")"; cpu="${4:?single logical CPU}"; mode="${5:?cohort}"; name="${6:?result file}"; shift 6
independent="$w/independent"
[[ -f "$independent" ]] || g++ -std=gnu++23 "$h/score_fast.cpp" -o "$independent"
case "$mode" in
  fixed) n=12;; dev) n=12;; devwide) n=24;; holdout) n=36;; confirm) n=24;; stress) n=18;;
  *) echo 'unknown phase' >&2; exit 2;;
esac
taskset -c "$cpu" python3 -B "$h/bench.py" "$t/gen" "$t/vis" "$independent" "$orig" "$h/excluded-prior.txt" "$w/$mode" "$w/$name.csv" "$mode" "$n" "$@"
cmp "$w/$mode/manifest.json" "$h/$mode.manifest.json"
