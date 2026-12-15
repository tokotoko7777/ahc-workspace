#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
cpu="$1";cases="$(realpath "$2")";tester="$(realpath "$3")";meta="$(realpath "$4")"
logs="$(realpath "$5")";exe="$(realpath "$6")"
mkdir -p "$logs/claims"
for i in $(seq 0 59);do
  a="$(printf %02d "$i")"
  [[ -e "$logs/stat-$a.csv" ]]&&continue
  if mkdir "$logs/claims/$a" 2>/dev/null; then
    f="$logs/claims/$a/data.csv"
    taskset -c "$cpu" python3 "$here/compare.py" "$tester" "$cases" "$meta" "$f" "static=$exe" --start "$((i*50))" --stop "$((i*50+50))" > "$logs/claims/$a/log.txt" 2>&1
    test "$(wc -l < "$f")" -eq 51
    mv "$f" "$logs/stat-$a.csv"
  fi
done
