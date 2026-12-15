#!/usr/bin/env bash
set -euo pipefail
# TOOLS INPUT_DIR META WORK OUT_BINARY CPU_IDS ...
here=$(cd "$(dirname "$0")" && pwd)
tools=$(realpath "$1");in=$(realpath "$2");meta=$(realpath "$3");mkdir -p "$4"
work=$(realpath "$4");candidate=$(realpath "$5")
read -r -a cpus <<< "${6:-0}"
sha256sum "$candidate" "$meta" >"$work/version-check.sha"
if [[ -e "$work/archive.sha" ]];then cmp "$work/version-check.sha" "$work/archive.sha";else cp "$work/version-check.sha" "$work/archive.sha";fi
worker(){
  local i="$1" j k
  for ((j=i;j<100;j+=${#cpus[@]}));do
    k=$(printf '%03d' "$j")
    if [[ -e "$work/full-$k.csv" ]];then [[ $(wc -l <"$work/full-$k.csv") == 31 ]];continue;fi
    taskset -c "${cpus[i]}" python3 -B "$here/measure.py" "$tools" "$in" "$meta" "$work/working-$k.csv"       "candidate_v2=$candidate" --start "$((j*30))" --stop "$((j*30+30))" --resume >"$work/part-$k.log"
    [[ $(wc -l <"$work/working-$k.csv") == 31 ]]
    mv "$work/working-$k.csv" "$work/full-$k.csv"
  done
}
p=()
for ((i=0;i<${#cpus[@]};++i));do worker "$i" & p+=("$!");done
x=0;for j in "${p[@]}";do wait "$j" || x=1;done
[[ "$x" == 0 ]]
[[ $(find "$work" -name 'full-*.csv' -type f | wc -l) == 100 ]]
