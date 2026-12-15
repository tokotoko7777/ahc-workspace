#!/usr/bin/env bash
# A single candidate. Each 25- or 50-case chunk is resumable.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
vis="$(realpath "${1:?official vis}")"
cases="$(realpath "${2:?cases}")"
meta="$(realpath "${3:?metadata}")"
mkdir -p "${4:?WORK for output}"
out="$(realpath "$4")"
candidate="$(realpath "${5:?binary}")"
read -r -a cpus <<< "${6:-0}"
sha256sum "$candidate" "$meta" >"$out/current.sha256"
if [[ -e "$out/previous.sha256" ]];then cmp "$out/current.sha256" "$out/previous.sha256";else cp "$out/current.sha256" "$out/previous.sha256";fi
len=$(( $(wc -l <"$meta")-1 ))
[[ "$len" == 2000 ]]
work(){
  local idx="$1" p cpu start stop
  cpu="${cpus[idx]}"
  for ((p=idx;p<80;p+=${#cpus[@]}));do
    start=$((p*25));stop=$((start+25))
    chunk=$(printf '%02d' "$p")
    if [[ -f "$out/formal-$chunk.csv" ]];then
      [[ $(wc -l <"$out/formal-$chunk.csv") == 26 ]]
      continue
    fi
    taskset -c "$cpu" python3 -B "$here/measure.py" "$vis" "$cases" "$meta" "$out/working-$chunk.csv" "candidate=$candidate" --start "$start" --stop "$stop" --resume > "$out/formal-$chunk.log"
    mv "$out/working-$chunk.csv" "$out/formal-$chunk.csv"
  done
}
pids=();for ((c=0;c<${#cpus[@]};++c));do work "$c" & pids+=("$!");done
code=0
for p in "${pids[@]}";do wait "$p"||code=1;done
[[ "$code" == 0 ]]
[[ $(find "$out" -name 'formal-*.csv' -type f | wc -l) == 80 ]]
