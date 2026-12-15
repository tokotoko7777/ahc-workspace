#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
vis=$(realpath "$1");cases=$(realpath "$2");meta=$(realpath "$3");mkdir -p "$4";out=$(realpath "$4")
candidate=$(realpath "$5")
read -r -a cpus <<< "${6:-0}"
sha256sum "$candidate" "$meta" >"$out/check.sha"
if [[ -f "$out/manifest.sha" ]];then cmp "$out/check.sha" "$out/manifest.sha";else cp "$out/check.sha" "$out/manifest.sha";fi
pids=()
worker(){
  local k="$1" q pid
  for ((q=k;q<80;q+=${#cpus[@]}));do
   pid=$(printf '%02d' "$q")
   if [[ -f "$out/new-$pid.csv" ]];then [[ $(wc -l <"$out/new-$pid.csv") == 26 ]];continue;fi
   taskset -c "${cpus[k]}" python3 -B "$here/measure.py" "$vis" "$cases" "$meta" "$out/wip-$pid.csv"      "revisit=$candidate" --start "$((q*25))" --stop "$((q*25+25))" --resume >"$out/new-$pid.log"
   mv "$out/wip-$pid.csv" "$out/new-$pid.csv"
  done
}
for ((i=0;i<${#cpus[@]};++i));do worker "$i" &pids+=("$!");done
for j in "${pids[@]}";do wait "$j";done
test "$(find "$out" -name 'new-*.csv'|wc -l)" == 80
