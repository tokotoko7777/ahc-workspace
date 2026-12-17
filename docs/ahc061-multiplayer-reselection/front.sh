#!/usr/bin/env bash
set -eu
b=$1;src=$2;t=$3;d=$4
s=$b/v4,6,88,10,8,1250,197512143
for i in 0 6 12 18 24 30; do
  python3 -B "$(dirname "$0")"/bench.py "$t" "$src" "$d/front$i" --mp --locked --start "$i" --end "$((i+6))" old="$b/old" adapt="$b/adapt" strong="$b/old_study",6,88,10,8,1250 shadow=$s,1,0,1,0 proxy=$s,4,0,0,0 root=$s,1,0,0,0 eps=$s,0,1,0,0 tactic=$s,0,0,0,1
done
