#!/usr/bin/env bash
# This is intentionally impossible to use as a shortcut around the sealed held gate.
set -euo pipefail
if (( $# < 5 ));then
  echo 'usage: reproduce_formal.sh OFFICIAL_DIR OLD_OFFICIAL_2000_LEDGER PINNED_BINARY WORK CPU[,CPU...]' >&2
  echo 'OFFICIAL_DIR/{tools.zip,system-seeds.txt,input,result,bin/release/{gen,vis}} required' >&2
  exit 2
fi
o="$(realpath "$1")"; old="$(realpath "$2")"; binary="$(realpath "$3")"
mkdir -p "$4"; work="$(realpath "$4")"; IFS=, read -r -a cpus <<< "$5"
cd "$(dirname "$0")"
gate="$(realpath results/GATE_RESULT.json)"
python3 -B - "$o" "$binary" "$gate" <<'PY'
import hashlib,json,sys
from pathlib import Path
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
x=json.loads(Path(sys.argv[3]).read_text())
assert x['eligible'] is True,'The frozen candidate did not clear the held gate.'
a=Path(sys.argv[1]);s=json.loads(Path("FREEZE.json").read_text())
assert sha(Path("frozen_candidate.cpp"))==s['source_sha']
assert sha(Path(sys.argv[2]))==s['binary_sha256']
assert sha(a/'tools.zip')=='0934a5019b97236d97907347f3910feb4fe4bd7c77bf016c76b9f251da08f7e7'
assert sha(a/'system-seeds.txt')=='0c2ffe8037c0c232ed9775b89a892fc1f68709a1582c83fd6bb609244cefcf32'
assert sha(a/'input')=='de78cad24af836d7727a489f960bbca2936037a2e36488ef76bbda4a7d49f49a'
assert sha(a/'result')=='34fbe2ecf682d2d6bc6472dff1e636911bca02cd937f627db678ca1cf53acd00'
PY
mkdir -p "$work"/{cases,runs}
if [ ! -d "$work/cases/in" ]; then (cd "$work/cases"; "$o/bin/release/gen" "$o/system-seeds.txt"); fi
test "$(find "$work/cases/in" -name '*.txt' -type f | wc -l)" -eq 2000
jobs=()
for i in "${!cpus[@]}";do
  taskset -c "${cpus[i]}" python3 -B replay_shard.py "$o/bin/release" "$work/cases/in" "$o/system-seeds.txt" "$binary" "$work/runs" FREEZE.json "$gate" --worker "$i" --workers "${#cpus[@]}" >"$work/shard-$i.log" 2>&1 &
  jobs+=("$!")
done
for j in "${jobs[@]}";do wait "$j";done
python3 -B formal_compare.py "$o" "$old" "$work/cases/in" "$work/runs" "$work/summary"
