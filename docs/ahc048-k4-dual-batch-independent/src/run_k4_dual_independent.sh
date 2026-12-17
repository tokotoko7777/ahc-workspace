#!/usr/bin/env bash
set -euo pipefail
which=$1
[[ "$which" == portfolio || "$which" == q19 ]]
g=(run/k4-dual-hold-nat run/k4-dual-hold-boundary run/k4-dual-hold-expensive run/k4-dual-hold-short run/k4-dual-hold-edge run/k4-dual-hold-other5 run/k4-dual-hold-other7 run/k4-dual-hold-other13 run/k4-dual-hold-other20)
if [[ ${2:-} == prepare ]]; then
 python3 - "$which" <<'PY'
import json,sys
from pathlib import Path
z=json.loads(Path('run/k4-dual-dev18/summary.json').read_text())
assert z['selected']==sys.argv[1] and z['checks']==72
PY
 sha256sum -c stage/k4-dual-frozen.sha256
 python3 stage/cases.py run/k4-dual-hold-nat-pool k4-dual-hold-nat-pool --count 128 --K 4
 python3 stage/select_k4_dual_independent.py run/k4-dual-hold-nat-pool "${g[0]}"
 python3 stage/cases.py "${g[1]}" k4-dual-hold-boundary --count 8 --K 4 --T 12004
 python3 stage/cases.py "${g[2]}" k4-dual-hold-expensive --count 8 --K 4 --T 12004 --D 10000
 python3 stage/cases.py "${g[3]}" k4-dual-hold-short --count 2 --K 4 --T 4000
 python3 stage/cases.py "${g[4]}" k4-dual-hold-edge --count 2 --K 4 --T 12003
 python3 stage/cases.py "${g[5]}" k4-dual-hold-other5 --count 1 --K 5 --T 16000
 python3 stage/cases.py "${g[6]}" k4-dual-hold-other7 --count 1 --K 7 --T 16000
 python3 stage/cases.py "${g[7]}" k4-dual-hold-other13 --count 1 --K 13 --T 16000
 python3 stage/cases.py "${g[8]}" k4-dual-hold-other20 --count 1 --K 20 --T 16000
 sha256sum stage/{K4_DUAL_INDEPENDENT_PROTOCOL.md,k4-dual-frozen.sha256,select_k4_dual_independent.py,run_k4_dual_independent.py,k4_dual_independent_gate.py,run_k4_dual_independent.sh,run_k4_dual.py,replay.py,render_replay.py} run/{render_only.cpp,k4_dual.cpp} bin/{render_only,k4_dual} official/tools/target/release/{gen,vis} run/k4-dual-dev18/summary.json run/k4-dual-hold-nat-pool/{meta.csv,seeds.txt} "${g[@]/%//meta.csv}" >stage/k4-dual-independent-frozen.sha256
 exit
fi
sha256sum -c stage/k4-dual-independent-frozen.sha256
taskset -c 6 python3 -u stage/run_k4_dual_independent.py "$which" run/k4-dual-hold48 "${g[@]}"
python3 stage/k4_dual_independent_gate.py run/k4-dual-hold48 "$which"
