#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
sha256sum -c HOLDOUT_IDENTITY.sha256
o="${AHC017_TOOLS:-../ahc017_cut_holes_20261216/official}"
g="${AHC017_GEN:-$o/tools/target/release/gen}"
v="${AHC017_VIS:-$o/tools/target/release/vis}"
for spec in frozenholdout:48 frozenstress:24; do
 name="${spec%:*}"; cnt="${spec#*:}"
 python3 src/bench_resume.py "$g" "$v" bin/independent "${AHC017_SEEDS:-$o/seeds}" src/excluded-prior.txt "run/$name" "results/$name.csv" "$name" "$cnt" \
    old14=bin/old14 hard=bin/hard dense6=bin/dense6 shadow=bin/shadow \
    --core "${CORE:-0}" --scorers "${SCORES:-1,2,3,4}" --score-timeout 180
done
python3 evaluate_gate.py | tee results/GATE_RESULT.log
