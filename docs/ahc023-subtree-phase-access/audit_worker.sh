#!/usr/bin/env bash
set -euo pipefail
# One worker per reserved core. Atomic claims divide 2,000 cases into 80 tasks.
here="$(cd "$(dirname "$0")" && pwd)"
cpu="${1:?CPU}"
audit="$(realpath "${2:?Existing validation run directory}")"
vis="$(realpath "${3:?Official vis}")"
seed="$(realpath "${4:?Original 2,000 seeds}")"
exe="$(realpath "${5:?Frozen GNU C++23 candidate}")"
mkdir -p "$audit/claims"
for i in $(seq 0 79); do
    q="$(printf %02d "$i")"
    [[ -f "$audit/cand-$q.csv" ]] && continue
    if mkdir "$audit/claims/$q" 2>/dev/null; then
        taskset -c "$cpu" python3 "$here/compare.py" "$vis" "$audit/in" "$seed" "$audit/claims/$q/data.csv" frozen="$exe" --shards 80 --shard "$i" > "$audit/claims/$q/output.log" 2>&1
        test "$(wc -l < "$audit/claims/$q/data.csv")" -eq 26
        mv "$audit/claims/$q/data.csv" "$audit/cand-$q.csv"
    fi
done
