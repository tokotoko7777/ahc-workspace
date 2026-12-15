#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
tool=$(realpath "$1");cases=$(realpath "$2");meta=$(realpath "$3")
mkdir -p "$4";out=$(realpath "$4");code=$(realpath "$5")
read -r -a cpus <<< "${6:?CPUs with spaces}"
sha256sum "$code" "$meta" >"$out/check.sha"
if [[ -f "$out/manifest.sha" ]];then cmp "$out/check.sha" "$out/manifest.sha";else cp "$out/check.sha" "$out/manifest.sha";fi
pids=()
run(){
  local k="$1" j tx
  for ((j=k;j<75;j+=${#cpus[@]}));do
    printf -v tx '%02d' "$j"
    if [[ -f "$out/full-$tx.csv" ]];then [[ $(wc -l < "$out/full-$tx.csv") == 41 ]];continue;fi
    taskset -c "${cpus[k]}" python3 -B "$here/measure.py" "$tool" "$cases" "$meta" "$out/wip-$tx.csv" "revisit=$code"  \
       --start "$((j*40))" --stop "$((j*40+40))" >"$out/shard-$tx.log"
    mv "$out/wip-$tx.csv" "$out/full-$tx.csv"
  done
}
for ((k=0;k<${#cpus[@]};++k));do run "$k" &pids+=("$!");done
fail=0;for p in "${pids[@]}";do wait "$p"||fail=1;done
test "$fail" -eq 0
test "$(find "$out" -name 'full-*.csv'|wc -l)" -eq 75
