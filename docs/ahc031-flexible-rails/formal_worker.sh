#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
tools=$(realpath "$1");cases=$(realpath "$2");meta=$(realpath "$3")
mkdir -p "$4";out=$(realpath "$4");candidate=$(realpath "$5")
read -r -a cpus <<< "${6:?CPU list}"
sha256sum "$candidate" "$meta" >"$out/check.sha"
if [[ -f "$out/manifest.sha" ]];then cmp "$out/check.sha" "$out/manifest.sha";else cp "$out/check.sha" "$out/manifest.sha";fi
pids=()
run(){
  local k="$1" j tx
  for ((j=k;j<80;j+=${#cpus[@]}));do
    printf -v tx '%02d' "$j"
    if [[ -f "$out/full-$tx.csv" ]];then [[ $(wc -l < "$out/full-$tx.csv") == 26 ]];continue;fi
    taskset -c "${cpus[k]}" python3 -B "$here/measure.py" "$tools" "$cases" "$meta" "$out/wip-$tx.csv" revisit="$candidate" \
       --start "$((j*25))" --stop "$((j*25+25))" > "$out/p-$tx.log"
    mv "$out/wip-$tx.csv" "$out/full-$tx.csv"
  done
}
for ((k=0;k<${#cpus[@]};++k));do run "$k" &pids+=( "$!" );done
err=0;for pid in "${pids[@]}";do wait "$pid"||err=1;done
test "$err" -eq 0
test "$(find "$out" -name 'full-*.csv'|wc -l)" -eq 80
