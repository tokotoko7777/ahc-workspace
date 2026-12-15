#!/usr/bin/env bash
set -euo pipefail
# ./reproduce.sh check
# ./reproduce.sh held|fixed WORK OFFICIAL_GEN OFFICIAL_TESTER
# ./reproduce.sh formal WORK OFFICIAL_GEN OFFICIAL_TESTER OFFICIAL_CACHE PREVIOUS_AUDIT [CPU_COUNT]
dir=$(cd "$(dirname "$0")" && pwd)
mode=${1:-check}
if [[ "$mode" == check ]];then cd "$dir";sha256sum -c SHA256SUMS;exit;fi
out=$(realpath -m "${2:?work}")
gen=$(realpath "${3:?official gen}")
test=$(realpath "${4:?official tester}")
mkdir -p "$out";cd "$out"
g++ -std=gnu++23 "$dir/candidate.cpp" -o candidate
g++ -std=gnu++23 "$dir/incumbent.cpp" -o incumbent
g++ -std=gnu++23 -DADAPT_MODE=0 "$dir/candidate.cpp" -o more
g++ -std=gnu++23 -DADAPT_EQUAL=1 "$dir/candidate.cpp" -o count
if [[ "$mode" == held ]];then
    "$gen" "$dir/seeds/hold.txt" -v -d in > meta.csv
    python3 "$dir/validate.py" "$test" in meta.csv held.csv baseline=./incumbent more=./more candidate=./candidate count=./count
    python3 "$dir/summarize.py" more held.csv --split
elif [[ "$mode" == fixed ]];then
    "$gen" "$dir/seeds/kernel.txt" -v -d in > meta.csv
    g++ -std=gnu++23 -DAHC045_DIAGNOSTIC -DADAPT_BUNDLE=1 -DADAPT_MS=300 -DADAPT_COMPARE=1 "$dir/survival_study.cpp" -o cache
    g++ -std=gnu++23 "$dir/unit_multicut.cpp" -o unit
    ./unit
    python3 "$dir/validate.py" "$test" in meta.csv fixed.csv cache=./cache
elif [[ "$mode" == formal ]];then
    g++ -std=gnu++23 "$dir/refresh_candidate.cpp" -o official_candidate
    data=$(realpath "${5:?official cache}")
    prior=$(realpath "${6:?previous audit table directory}")
    n=${7:-1}
    "$gen" "$data/seeds" -v -d in > meta.csv
    cmp meta.csv "$data/input"
    mkdir -p system; pids=()
    for ((i=0;i<n;++i));do
       cmd=(python3 "$dir/validate.py" "$test" in meta.csv "system/formal-$i.csv" candidate=./official_candidate --shards "$n" --shard "$i")
       if [[ "$n" == 1 ]];then "${cmd[@]}";else taskset -c "$i" "${cmd[@]}" & pids+=("$!");fi
    done
    for x in "${pids[@]}";do wait "$x";done
    python3 "$dir/audit.py" "$data" in system "$prior" audit
else exit 2;fi
