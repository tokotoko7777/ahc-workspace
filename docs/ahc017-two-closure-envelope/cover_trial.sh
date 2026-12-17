#!/usr/bin/env bash
# bash cover_trial.sh TOOLS BIN RUN CPU START END
set -euo pipefail
h=$(cd "$(dirname "$0")" && pwd)
tools=$(realpath "$1");b=$(realpath "$2");root=$(realpath "$3")
taskset -pc "$4" $$ >/dev/null
s="$b/cover-study"
for ((i=$5;i<$6;i++));do
  python3 -B "$h/bench.py" "$tools/target/release/vis" "$b/score" "$root/later" "$root/later/results/batch-$i" \
    --start "$i" --end "$((i+1))" old="$b/old" hard="$b/hard" pair="$s,11" pairshadow="$s,12" tri="$s,13" trishadow="$s,14"
done
