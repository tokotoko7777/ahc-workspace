#!/usr/bin/env bash
set -euo pipefail
# tester/replay/game-inputs/metadata/output/control/candidate/cpu list
tester="$1"; fast="$2"; cases="$3"; meta="$4"; out="$5"; control="$6"; candidate="$7"; cpus="$8"; forecast="$9"
here="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$out/claimed"
read -r -a cpu <<< "$cpus"
work() {
   local core="$1"
   for n in $(seq 0 39); do
      if mkdir "$out/claimed/$n" 2>/dev/null; then
         local q="$(printf '%02d' "$n")"
         taskset -c "$core" python3 -B "$here/measure.py" "$tester" "$fast" "$cases" "$meta" "$out/working-$q.csv" \
            "control=$control" "candidate=$candidate" "forecast2=$forecast" --start "$((n*50))" --stop "$((n*50+50))" --every-python 23 > "$out/part-$q.log"
         mv "$out/working-$q.csv" "$out/full-$q.csv"
      fi
   done
}
pids=()
for c in "${cpu[@]}"; do work "$c" & pids+=("$!"); done
rc=0
for v in "${pids[@]}"; do wait "$v" || rc=1; done
test "$rc" = 0
test "$(find "$out" -maxdepth 1 -type f -name 'full-*.csv' | wc -l)" = 40

