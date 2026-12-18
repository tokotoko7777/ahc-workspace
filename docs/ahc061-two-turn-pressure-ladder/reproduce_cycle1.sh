#!/usr/bin/env bash
# bash reproduce_cycle1.sh official_gen official_tester rival-gate.tar.gz strong_src incumbent_src cpu lock
set -euo pipefail
cd "$(dirname "$0")"
gen=$1 tester=$2 archived=$3 strongsrc=$4 oldsrc=$5 cpu=$6 lock=$7
mkdir -p build
python3 -B restore.py "$gen" "$archived" ahc061-multiplayer-reselection/seeds/pilot.csv fixed historical/pilot
cmp pilot.csv historical/pilot/meta.csv
g++ -std=gnu++23 -DSTUDY "$oldsrc" -o build/old
g++ -std=gnu++23 -DCHOICE=0 "$strongsrc" -o build/strong
g++ -std=gnu++23 -DCHOICE=0 -DWIDTH=136 "$strongsrc" -o build/more
g++ -std=gnu++23 candidate.cpp -o build/conditional
g++ -std=gnu++23 -DBRIDGE=2 candidate.cpp -o build/shadow
g++ -std=gnu++23 unit.cpp -o build/unit
build/unit
for start in 0 4 8 12 16 20 24 28 32; do
    ( flock -x 7; taskset -c "$cpu" python3 -B tools/bench.py "$tester" historical/pilot "runs/pilot-$start" \
       --start "$start" --end "$((start+4))" old=build/old strong=build/strong more=build/more shadow=build/shadow conditional=build/conditional
    ) 7<"$lock"
done
python3 -B summarize.py runs
