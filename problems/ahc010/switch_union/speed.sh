#!/usr/bin/env bash
set -euo pipefail
r="$(cd "$(dirname "$0")" && pwd)"
v1="$(realpath "${1:?v1 generated single file}")"
gen="$(realpath "${2:?official gen}")"
vis="$(realpath "${3:?official vis}")"
out="$(realpath -m "${4:?unused output directory}")"
pin=()
if [[ -n "${5-}" ]]; then pin=(taskset -c "$5"); fi
mkdir -p "$out/v1" "$out/v2"
cp "$v1" "$out/v1/submission.cpp"
python3 -B "$r/make_fast.py" "$v1" > "$out/v2/submission.cpp"
for n in 1 2; do
  g++ -std=c++23 "$out/v$n/submission.cpp" -o "$out/v$n/solver"
  g++ -std=c++23 -I "$out/v$n" "$r/fixed_work.cpp" -o "$out/v$n/fixed_work"
done
g++ -std=c++23 -I "$out/v2" "$r/test.cpp" -o "$out/test"
"${pin[@]}" "$out/test" | tee "$out/test.log"
python3 -B - "$out" "${pin[@]}" <<'PY'
import csv, subprocess, sys
from pathlib import Path
out=Path(sys.argv[1])
pin=sys.argv[2:]
match=None
with (out/'fixed_work.csv').open('w',newline='') as f:
    w=csv.writer(f)
    w.writerow(['iteration','version','ms','raw_trace','raw_evaluated','raw_accepted','union_trace','union_evaluated','union_accepted'])
    for i,v in enumerate((1,2,2,1,2,1,1,2)):
        p=subprocess.run([*pin,out/f'v{v}'/'fixed_work'],capture_output=True,text=True,check=True,timeout=10)
        sig=p.stdout.split()
        if match is None:match=sig
        elif sig!=match:raise ValueError('fixed work changed semantics')
        w.writerow([i,v,p.stderr.strip(),*sig]);f.flush()
        print(i,v,p.stderr.strip(),*sig,flush=True)
PY
"${pin[@]}" python3 -B "$r/benchmark.py" "$gen" "$vis" "$out/scoring" "$out/v1/solver" "$out/v2/solver" "$r/speed-seeds"

