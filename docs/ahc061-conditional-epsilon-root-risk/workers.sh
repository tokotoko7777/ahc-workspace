#!/usr/bin/env bash
set -euo pipefail
# tester case-dir meta output candidate CPU-LIST. Repeat with identical args to resume.
here=$(cd "$(dirname "$0")" && pwd)
tester=$(realpath "$1");in=$(realpath "$2");meta=$(realpath "$3")
mkdir -p "$4"
out=$(realpath "$4");candidate=$(realpath "$5")
read -r -a cpus <<< "${6:-0}"
sha256sum "$candidate" "$meta" >"$out/proposed.sha"
if [[ -e "$out/manifest.sha" ]];then cmp "$out/proposed.sha" "$out/manifest.sha";else cp "$out/proposed.sha" "$out/manifest.sha";fi
pids=()
for ((i=0;i<${#cpus[@]};++i));do
  (taskset -c "${cpus[i]}" python3 -B "$here/compare.py" "$tester" "$in" "$meta" "$out/new-$i.csv"     "candidate_revisit=$candidate" --shards "${#cpus[@]}" --shard "$i" --resume) >"$out/$i.log" 2>&1 &
  pids+=("$!")
done
code=0
for j in "${pids[@]}";do wait "$j"||code=1;done
[[ "$code" == 0 ]]
