#!/usr/bin/env bash
set -euo pipefail
prior="$1"
expected="$2"
cap="${3:-25}"
python3 -B - "$prior" "$expected" "$cap" <<'PY'
import json,sys,hashlib
from pathlib import Path
prior,expected,cap=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
assert 0<expected<2000 and cap in (15,25)
p=Path('run/v1-authentic2000')
assert not (p/'SUMMARY.json').exists() and not (p/'all-rows.json.gz').exists()
r=json.loads(Path(prior).read_text().splitlines()[-1])
assert r['status']=='clean_batch_complete' and r['legal_done']==expected and 1<=r['newly_saved']<=25
cases=sorted((p/'cases').iterdir())
assert len(cases)==expected and all(c.name==f'{i:04}' and (c/'result.json').is_file() and (c/'solver-complete.json').is_file() for i,c in enumerate(cases))
print('Previous deterministic checkpoint stored:',expected,flush=True)
PY
test "$(stat -c '%d:%i' ../ahc-research-recovery-20261217/benchmark.lock)" = '65040:1222241'
( cd stage/ahc023-authentic2000-v1-batch-protocol && sha256sum -c SHA256SUMS >/dev/null )
n="$((2000-expected))"
if (( n > cap )); then n="$cap"; fi
record="run/auth-v1-compute-batch-from${expected}.log"
test ! -e "$record"
set -o noclobber
exec taskset -c 8 python3 -B stage/ahc023-authentic2000-v1-batch-protocol/formal_v1_chunked.py --authorize run/auth-v1-parent-approval.json --max-new-cases "$n" >"$record" 2>&1
