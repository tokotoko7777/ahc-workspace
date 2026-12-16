#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
vis=$(realpath "${1:?official vis}")
read -ra cpus <<< "${2:-1 2 3 4 5 6 7}"
mkdir -p results outputs runtime
sha256sum -c source/SHA256SUMS --ignore-missing >/dev/null 2>&1 || (cd source && sha256sum -c SHA256SUMS)
pids=()
for i in "${!cpus[@]}";do
 python3 -B run_shard.py "$vis" in generated.csv build/old build/new "results/shard-$i.csv" "outputs/shard-$i" --shards "${#cpus[@]}" --shard "$i" --cpu "${cpus[$i]}" > "runtime/shard-$i.log" 2>&1 &
 pids+=("$!")
done
bad=0
for job in "${pids[@]}";do wait "$job" || bad=1;done
cat runtime/shard-*.log
exit "$bad"
