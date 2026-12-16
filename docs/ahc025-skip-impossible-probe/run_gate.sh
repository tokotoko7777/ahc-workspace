#!/usr/bin/env bash
set -euo pipefail
core=${1:-1}
for part in balanced-held natural-held stress high-guard timing; do
 arms=(old=frozen/incumbent candidate=frozen/candidate)
 strict=()
 if [[ $part == balanced-held || $part == natural-held || $part == stress ]]; then arms+=(legacy_more=frozen/legacy_more); fi
 if [[ $part == high-guard && ${AHC025_LIVE_GUARD:-0} == 1 ]]; then strict+=(--strict); fi
 taskset -c "$core" python3 -B publication/paired.py official "run/$part" "run/$part.csv" "results/gate-$part.csv" "${arms[@]}" "${strict[@]}" --resume
done
python3 -B publication/acceptance.py results publication/frozen_scope.json results/acceptance.json
