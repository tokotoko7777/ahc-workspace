#!/usr/bin/env bash
set -euo pipefail
dir="$(cd "$(dirname "$0")" && pwd)"
tools="$1"; inputs="$2"; meta="$3"; out="$4"; cpus="$5"; shift 5
arm=( "$@" ); mkdir -p "$out/claimed"
one() {
  local cpu="$1" part
  for i in $(seq 0 49); do
    if mkdir "$out/claimed/$i" 2>/dev/null; then
      part="$(printf '%02d' "$i")"
      taskset -c "$cpu" python3 -B "$dir/measure.py" "$tools" "$inputs" "$meta" "$out/working-$part.csv" "${arm[@]}" --start "$((i*100))" --stop "$((i*100+100))" > "$out/part-$part.log"
      mv "$out/working-$part.csv" "$out/full-$part.csv"
    fi
  done
}
read -r -a c <<< "$cpus"
pids=(); for cpu in "${c[@]}"; do one "$cpu" & pids+=("$!"); done
failed=0
for pid in "${pids[@]}"; do wait "$pid" || failed=1; done
test "$failed" -eq 0
