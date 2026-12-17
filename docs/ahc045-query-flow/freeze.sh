#!/usr/bin/env bash
# Freezes one chosen source and timing design before generating a held input.
set -euo pipefail
cd "$(dirname "$0")"
test ! -e checkpoints/frozen.sha256
name=${1:?a tested source name}
shift
[[ $# -ge 2 ]] # distinct controls, fixed before observing any holdout
[[ "$name" != base ]]
for s in hold_natural hold_small hold_medium hold_dense hold_large hold_giant;do [[ ! -e dev/$s/manifest.json ]];done
cp "src/$name.cpp" src/nominee.cpp
cp "bin/$name" bin/nominee
printf '%s\n' "$name" >checkpoints/recipe.txt
printf '%s\n' "$@" >checkpoints/controls.txt
sha256sum GATE.md run_holdout.sh run_authentic.sh src/{incumbent,nominee}.cpp "src/$name.cpp" "bin/$name" src/*.inc \
  tests/{flow_run_v3,flow_audit_v3,replay_case,replay_saved,verify_path_certificate,validate_reuse,independent,gate,compare,formal,audit_authentic,case_identity}.py \
  dev/{generate.py,spec.json} history/excluded-used-seeds.txt checkpoints/{controls,recipe,terminal}.txt bin/{nominee,solver_time} official/{gen,tester,seeds.txt} >checkpoints/frozen.sha256
for arm in "$@";do sha256sum "bin/$arm" "src/$arm.cpp" >>checkpoints/frozen.sha256;done
sha256sum -c --quiet checkpoints/frozen.sha256
date -Ins >checkpoints/frozen-time.txt
python3 dev/generate.py hold_natural hold_small hold_medium hold_dense hold_large hold_giant >logs/generate-hold.log
sha256sum dev/hold_*/{manifest.json,meta.csv,seeds.txt} >checkpoints/holdout.sha256
sha256sum -c --quiet checkpoints/holdout.sha256
date -Ins >checkpoints/generated-time.txt
