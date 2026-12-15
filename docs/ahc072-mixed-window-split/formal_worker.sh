#!/usr/bin/env bash
set -euo pipefail
# The wrapper is explicit about case partition, binary paths, and pinning.
vis="$1"; cases="$2"; meta="$3"; out="$4"; control="$5"; candidate="$6"; cpus="$7"
here="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$out/claimed"
read -r -a cpu <<< "$cpus"
work() {
   local c="$1"
   for k in $(seq 0 39); do
     local claim="$out/claimed/$k"
     if mkdir "$claim" 2>/dev/null; then
       part="$(printf '%02d' "$k")"
       taskset -c "$c" python3 -B "$here/measure.py" "$vis" "$cases" "$meta" "$out/working-$part.csv" \
          "control=$control" "candidate=$candidate" --start "$((k*50))" --stop "$((k*50+50))" > "$out/part-$part.log"
       mv "$out/working-$part.csv" "$out/full-$part.csv"
     fi
   done
}
pids=()
for c in "${cpu[@]}"; do
  work "$c" & pids+=("$!")
done
code=0
for pid in "${pids[@]}"; do wait "$pid" || code=1; done
test "$code" -eq 0
test "$(find "$out" -maxdepth 1 -name 'full-*.csv' -type f | wc -l)" -eq 40

