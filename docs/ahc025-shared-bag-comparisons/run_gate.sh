#!/usr/bin/env bash
set -euo pipefail
# Run from the research directory. Use one isolated CPU; controls use the same
# 1,320-ms deadline and physical Q. Legacy48 samples 48 old path hypotheses.
core=${1:-1}
for part in holdout natural-hold stress low-guard timing; do
  arms=(old=frozen/incumbent candidate=frozen/candidate)
  extra=()
  if [[ $part == low-guard ]]; then extra+=(--strict); fi
  if [[ $part == holdout || $part == natural-hold || $part == stress ]]; then
     arms+=(old_more=frozen/old_more legacy48=frozen/legacy48)
  fi
  taskset -c "$core" python3 -B publication/paired.py official "run/$part" "run/$part.csv" "results/gate-$part.csv" "${arms[@]}" "${extra[@]}" --resume
done
python3 -B publication/acceptance.py results results/acceptance.json
