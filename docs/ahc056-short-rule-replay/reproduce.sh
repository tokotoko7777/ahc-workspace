#!/usr/bin/env bash
set -euo pipefail
# ./reproduce.sh check
# ./reproduce.sh held|fixed WORK OFFICIAL_GEN OFFICIAL_VIS
# ./reproduce.sh formal WORK OFFICIAL_GEN OFFICIAL_VIS SOURCE_CACHE PREVIOUS_AUDIT [DEDICATED_CPUS]
dir=$(cd "$(dirname "$0")" && pwd)
mode=${1:-check}
if [[ "$mode" == check ]]; then
    cd "$dir"; sha256sum -c SHA256SUMS; exit
fi
output=$(realpath -m "${2:?output dir}")
gen=$(realpath "${3:?gen}")
vis=$(realpath "${4:?vis}")
mkdir -p "$output"; cd "$output"
g++ -std=gnu++23 "$dir/candidate.cpp" -o candidate
g++ -std=gnu++23 "$dir/wildcard.cpp" -o wild
g++ -std=gnu++23 -DWILD_ROUTE_CONTROL=1 "$dir/wildcard.cpp" -o control
g++ -std=gnu++23 "$dir/incumbent.cpp" -o baseline
if [[ "$mode" == held ]]; then
    "$gen" "$dir/seeds/hold.txt" -v -d in > meta.csv
    python3 "$dir/compare.py" "$vis" in meta.csv held.csv baseline=./baseline control=./control wild=./wild candidate=./candidate
    python3 "$dir/summarize.py" control held.csv --by-length
elif [[ "$mode" == fixed ]]; then
    "$gen" "$dir/seeds/kernel.txt" -v -d in > meta.csv
    g++ -std=gnu++23 -DKERNEL_DIRECT -DDIRECT_WILD=0 "$dir/fixed_direct.cpp" -o hash
    g++ -std=gnu++23 -DKERNEL_DIRECT "$dir/fixed_direct.cpp" -o direct
    g++ -std=gnu++23 -DKERNEL_DIRECT "$dir/fixed_speed.cpp" -o speed
    g++ -std=gnu++23 "$dir/test_probe.cpp" -o unit
    g++ -std=gnu++23 "$dir/test_trajectory.cpp" -o trace
    ./unit; ./trace
    python3 "$dir/compare.py" "$vis" in meta.csv fixed.csv hash=./hash direct=./direct speed=./speed
elif [[ "$mode" == formal ]]; then
    data=$(realpath "${5:?official source cache}")
    prior=$(realpath "${6:?previous AHC056 audit case table}")
    cpus=${7:-1}
    "$gen" "$data/official-seeds.txt" -v -d in > meta.csv
    cmp meta.csv "$data/official-inputs.csv"
    mkdir -p system
    pids=()
    for ((i=0;i<cpus;++i)); do
        cmd=(python3 "$dir/compare.py" "$vis" in meta.csv "system/formal-$i.csv"
            candidate=./candidate control=./control wild=./wild --shards "$cpus" --shard "$i")
        if [[ "$cpus" == 1 ]]; then "${cmd[@]}"; else taskset -c "$i" "${cmd[@]}" & pids+=("$!"); fi
    done
    for pid in "${pids[@]}"; do wait "$pid"; done
    python3 "$dir/audit.py" "$data" in system "$prior" audit
else exit 2
fi
