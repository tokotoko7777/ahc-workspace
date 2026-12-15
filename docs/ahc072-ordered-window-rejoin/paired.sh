#!/usr/bin/env bash
set -euo pipefail
p="$(cd "$(dirname "$0")" && pwd)"
vis="$1"; cohort="$2"; out="$3"; cpus="$4"; shift 4
mkdir -p "$out/claims"
n="$(($(wc -l < "$cohort/meta.csv")-1))"
read -r -a cores <<< "$cpus"
arms=("$@")
work() {
  local c="$1" i
  for ((i=0;i<n;i+=4));do
    j="$(printf %04d "$i")"
    if mkdir "$out/claims/$j" 2>/dev/null;then
      taskset -c "$c" python3 -B "$p/measure.py" "$vis" "$cohort/in" "$cohort/meta.csv" "$out/tmp-$j.csv" "${arms[@]}" --start "$i" --stop "$((i+4))" > "$out/part-$j.log"
      mv "$out/tmp-$j.csv" "$out/full-$j.csv"
    fi
  done
}
pids=()
for c in "${cores[@]}";do work "$c" & pids+=("$!");done
code=0
for k in "${pids[@]}";do wait "$k" || code=1;done
test "$code" -eq 0
first="$(find "$out" -name 'full-*.csv'|sort|head -n 1)"
head -n1 "$first" > "$out/pair.csv"
for k in "$out"/full-*.csv;do tail -n+2 "$k" >> "$out/pair.csv";done
test "$(wc -l < "$out/pair.csv")" -eq "$((n*${#arms[@]}+1))"
