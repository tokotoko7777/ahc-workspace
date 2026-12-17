#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
test -s checkpoints/GATE.PASSED && test -s checkpoints/GATE_READBACK.txt
sha256sum -c checkpoints/GATE.PASSED
sha256sum -c checkpoints/frozen.sha256
sha256sum -c checkpoints/holdout.sha256
archive=${1:?official numeric seeds,input,result path}
prior=${2:?prior 132-equivalent 3,000 compact case shards path}
workers=${3:-7}
test "$(sha256sum "$archive/seeds"|cut -d' ' -f1)" = e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618
test "$(sha256sum src/nominee.cpp|cut -d' ' -f1)" = 82168da440d31b60f784c30980e011766f89a11beb83d918a20c95ecf3ab606d
mkdir -p authentic/rows
if [[ ! -s authentic/meta.csv ]]; then official/gen "$archive/seeds" -v -d authentic/in >authentic/meta.csv; fi
python3 tests/case_identity.py "$archive/input" "$prior" authentic/meta.csv authentic/in
if [[ ! -f authentic/frozen.txt ]];then
 printf '%s\n' "$workers" >authentic/frozen.txt
 sha256sum bin/nominee official/{tester,gen} src/nominee.cpp tests/{validate_reuse,case_identity,audit_authentic}.py >>authentic/frozen.txt
fi
[[ "$(head -1 authentic/frozen.txt)" == "$workers" ]]
tail -n +2 authentic/frozen.txt | sha256sum -c
date -Ins >>authentic/start-time.txt
jobs=()
for ((i=0;i<workers;++i));do
 taskset -c "$i" python3 tests/validate_reuse.py official/tester authentic/in authentic/meta.csv "authentic/rows/formal-$i.csv" candidate=bin/nominee --shards "$workers" --shard "$i" --resume >"authentic/rows/formal-$i.log" 2>&1 &
 jobs+=("$!")
done
rc=0;for j in "${jobs[@]}";do wait "$j" || rc=1;done
if [[ "$rc" -ne 0 ]];then tail -n 4 authentic/rows/formal-*.log; exit 2;fi
python3 tests/audit_authentic.py "$archive" "$prior" authentic/rows authentic/in authentic/audit
python3 tests/auth_summary.py authentic/audit "$prior" authentic/rows
sha256sum authentic/audit/* >checkpoints/AUTHENTIC.sha256
sha256sum -c checkpoints/AUTHENTIC.sha256
date -Ins >>authentic/end-time.txt
