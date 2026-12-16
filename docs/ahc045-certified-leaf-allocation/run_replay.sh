#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
test -f checkpoints/GATE.PASSED
sha256sum -c checkpoints/TERMINAL.sha256
sha256sum -c checkpoints/HELD_BIN.sha256
test "$(sha256sum official/seeds.txt | cut -d' ' -f1)" = e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618
gen=official/tools/target/release/gen
tester=official/tools/target/release/tester
mkdir -p authentic/rows
if [[ ! -f authentic/meta.csv ]];then "$gen" official/seeds.txt -v -d authentic/in > authentic/meta.csv;fi
python3 - <<'PY'
import csv,hashlib
from pathlib import Path
old={}
for p in Path('import/publication/results/authentic').glob('cases-*.csv'):
    for r in csv.DictReader(p.open()):
        assert r['file'] not in old;old[r['file']]=r
assert len(old)==3000
for i,r in enumerate(csv.DictReader(open('authentic/meta.csv'))):
    assert r['file']==f'{i:04}' and r['seed']==old[r['file']]['seed']
    assert int(r['N'])==800
    assert [r[k] for k in ('M','Q','L','W')]==[old[r['file']][k] for k in ('m','q','l','w')]
    v=Path('authentic/in',r['file']+'.txt').read_bytes()
    assert hashlib.sha256(v).hexdigest()==old[r['file']]['input_sha']
assert i==2999
print('official gen original seeds and prior independently archived input hashes: 3000/3000',flush=True)
PY
workers=${1:-7}
if [[ ! -f authentic/FROZEN.txt ]];then
  printf '%s\n' "$workers" > authentic/FROZEN.txt
  sha256sum bin/frozen "$tester" "$gen" src/frozen.cpp >> authentic/FROZEN.txt
fi
[[ "$(head -1 authentic/FROZEN.txt)" == "$workers" ]]
tail -n +2 authentic/FROZEN.txt | sha256sum -c
declare -a pids=()
for ((i=0;i<workers;++i)); do
    taskset -c "$i" python3 tests/validate_late.py "$tester" authentic/in authentic/meta.csv "authentic/rows/formal-$i.csv" candidate=bin/frozen --shards "$workers" --shard "$i" --resume > "authentic/rows/formal-$i.log" 2>&1 &
    pids+=("$!")
done
for pid in "${pids[@]}";do wait "$pid";done
