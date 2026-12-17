#!/usr/bin/env bash
# bash run.sh TOOLS BIN RUN TAG CPU START END
set -euo pipefail
h=$(cd "$(dirname "$0")" && pwd)
tools=$(realpath "$1");b=$(realpath "$2");root=$(realpath "$3");tag=$4
taskset -pc "$5" $$ >/dev/null
s="$b/study"
for ((i=$6;i<$7;i++));do
  python3 -B "$h/bench.py" "$tools/target/release/vis" "$b/score" "$root/$tag" "$root/$tag/results/batch-$i" \
    --start "$i" --end "$((i+1))" old="$b/old" hard="$b/hard" exact="$s,1" shadow="$s,2" proxy="$s,4" direct="$s,6"
done
