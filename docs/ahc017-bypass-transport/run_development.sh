#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
o="${AHC017_TOOLS:-../ahc017_cut_holes_20261216/official}"
g="${AHC017_GEN:-$o/tools/target/release/gen}"
v="${AHC017_VIS:-$o/tools/target/release/vis}"
seed="${AHC017_SEEDS:-$o/seeds}"
setname="$1"; count="$2"; shift 2
arms=(); for name in "$@"; do arms+=("$name=bin/$name"); done
python3 src/bench_resume.py "$g" "$v" bin/independent "$seed" src/excluded-prior.txt "run/$setname" "results/$setname.csv" "$setname" "$count" "${arms[@]}" --core "${CORE:-0}" --scorers "${SCORES:-1,2,3,4}" --score-timeout 150
python3 src/paired_stats.py "results/$setname.csv" --out "results/$setname.json"
