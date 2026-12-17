#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
test -s checkpoints/GATE.PASSED && test -s checkpoints/GATE_READBACK.txt
sha256sum -c checkpoints/GATE.PASSED
sha256sum -c checkpoints/GATE.sha256
sha256sum -c checkpoints/BINARIES.sha256
archive=${1:?path to the three verified public files}; prior=${2:?previous 190-equivalent compact case shards}; workers=${3:-7}
test "$(sha256sum "$archive/seeds" | cut -d' ' -f1)" = e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618
mkdir -p authentic/rows
if [[ ! -f authentic/meta.csv ]];then official/gen "$archive/seeds" -v -d authentic/in > authentic/meta.csv;fi
python3 tests/case_identity.py "$archive/input" "$prior" authentic/meta.csv authentic/in
if [[ ! -f authentic/FROZEN.txt ]];then
  printf '%s\n' "$workers" > authentic/FROZEN.txt
  sha256sum bin/challenger official/{tester,gen} src/frozen.cpp >> authentic/FROZEN.txt
fi
[[ "$(head -1 authentic/FROZEN.txt)" == "$workers" ]]
tail -n +2 authentic/FROZEN.txt | sha256sum -c
declare -a jobs=()
for ((i=0;i<workers;++i)); do
    taskset -c "$i" python3 tests/validate_reuse.py official/tester authentic/in authentic/meta.csv "authentic/rows/formal-$i.csv" candidate=bin/challenger --shards "$workers" --shard "$i" --resume > "authentic/rows/formal-$i.log" 2>&1 &
    jobs+=("$!")
done
for j in "${jobs[@]}";do wait "$j";done
python3 tests/audit_authentic.py "$archive" "$prior" authentic/rows authentic/in authentic/audit
