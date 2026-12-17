#!/usr/bin/env bash
set -euo pipefail
guard=run/k4-dual-hold-short/in/0000.txt
if [[ ${1:-} == prepare ]]; then
 python3 - <<'PY'
import csv,json
from pathlib import Path
p=Path('run/k4-dual-hold48')
j=json.loads((p/'summary.json').read_text())
assert not j['independent_pass'] and not j['outside_identical']
r=[z for z in csv.DictReader((p/'scores.csv').open()) if z['case']=='k4-dual-hold-short.0000']
assert len(r)==3 and len(set(x['output_sha'] for x in r))>1
PY
 sha256sum stage/{K4_DUAL_GUARD_DIAGNOSTIC_PROTOCOL.md,diagnose_k4_guard_timing.py,run_k4_guard_diagnostic.sh,replay.py,render_replay.py} run/{render_only.cpp,k4_dual.cpp} bin/{render_only,k4_dual} official/tools/target/release/vis "$guard" run/k4-dual-hold48/summary.json >stage/k4-guard-diagnostic-frozen.sha256
 exit
fi
sha256sum -c stage/k4-guard-diagnostic-frozen.sha256
taskset -c 6 python3 -u stage/diagnose_k4_guard_timing.py run/k4-dual-guard-repeat
