#!/usr/bin/env bash
set -eu
p="$(cd "$(dirname "$0")" && pwd)"
home="$(realpath "$1")"
cd "$home"
for i in $(seq 1 360);do test -s FORMAL_CHOSEN && break;sleep 5;done
test -s FORMAL_CHOSEN
read -r tag <FORMAL_CHOSEN
test "$tag" = narrow || test "$tag" = wide
for mark in 160 500 1000 1500 2000;do
  out="$home/checkpoints/ahc017-formal-$tag-$mark.tar.gz"
  if [[ -s "$out" ]];then continue;fi
  for delay in $(seq 1 480);do
    done_count="$(find "formal-$tag/scored-new" -maxdepth 1 -name '[0-9][0-9][0-9][0-9].json' | wc -l)"
    if [[ "$done_count" -ge "$mark" ]];then break;fi
    sleep 10
  done
  test "$done_count" -ge "$mark"
  taskset -c 8 python3 "$p/checkpoint.py" "formal-$tag" "$out" --source "frozen-$tag/candidate.cpp" --exe "frozen-$tag/candidate"
done
