#!/usr/bin/env bash
set -euo pipefail
prereg=run/k4-dual-formal-prereg
ref=run/render-formal
d=(run/k4-dual-formal-solo-boundary run/k4-dual-formal-solo-eligible run/k4-dual-formal-solo-short run/k4-dual-formal-solo-edge run/k4-dual-formal-solo-k20)
if [[ ${1:-} == prepare ]]; then
 sha256sum -c stage/k4-guard-v3-frozen.sha256 >/dev/null
 mkdir "$prereg"
 python3 stage/cases.py "${d[0]}" k4-dual-formal-solo-boundary --count 3 --K 4 --T 12004 --D 10000
 python3 stage/cases.py "${d[1]}" k4-dual-formal-solo-eligible --count 3 --K 4 --T 64000
 python3 stage/cases.py "${d[2]}" k4-dual-formal-solo-short --count 1 --K 4 --T 4000
 python3 stage/cases.py "${d[3]}" k4-dual-formal-solo-edge --count 1 --K 4 --T 12003
 python3 stage/cases.py "${d[4]}" k4-dual-formal-solo-k20 --count 1 --K 20 --T 16000
 python3 stage/k4_dual_formal_solo_plan.py "$prereg/solo9.csv" "${d[@]}"
 sha256sum stage/{K4_DUAL_FORMAL_PROTOCOL.md,k4_dual_formal_run.py,k4_dual_formal_audit.py,k4_dual_formal_solo_plan.py,run_k4_dual_formal.sh,replay.py,replay_bits.py,cases.py,k4-guard-v3-frozen.sha256}  run/k4_dual.cpp bin/k4_dual official/tools/target/release/vis official/tools/target/release/gen  "$ref"/archive/{seeds,inputs,scores,ranks} "$ref"/{verified-cases.csv,gen-current.csv} "$ref"/scored/{audit.json,audit-*.csv}  "$prereg"/solo9.csv "${d[@]/%//meta.csv}" "${d[@]/%//seeds.txt}"  "${d[0]}"/in/* "${d[1]}"/in/* "${d[2]}"/in/* "${d[3]}"/in/* "${d[4]}"/in/*  run/k4-guard-v3/{summary.json,audit_readback.json} >stage/k4-dual-formal-frozen.sha256
 exit
fi
test "${1:-}" = approved
sha256sum -c stage/k4-dual-formal-frozen.sha256
test ! -e run/k4-dual-formal-preflight && test ! -e run/k4-dual-formal-solo9 && test ! -e run/k4-dual-formal-2000
date -Iseconds | tee run/k4-dual-formal-preflight-start.txt
python3 -u stage/k4_dual_formal_audit.py "$ref" run/k4-dual-formal-preflight
date -Iseconds | tee run/k4-dual-formal-solo-start.txt
taskset -c 6 python3 -u stage/k4_dual_formal_run.py solo "$prereg"/solo9.csv run/k4-dual-formal-solo9
date -Iseconds | tee run/k4-dual-formal-batch-start.txt
python3 -u stage/k4_dual_formal_run.py batch run/k4-dual-formal-preflight/baseline114.csv run/k4-dual-formal-2000
date -Iseconds | tee run/k4-dual-formal-batch-end.txt
python3 -u stage/k4_dual_formal_audit.py "$ref" run/k4-dual-formal-preflight --batch run/k4-dual-formal-2000
