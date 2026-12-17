#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
archive=${1:?official numerical archive with seeds,input,result}
prior=${2:?exact previous 64-equivalent case shards}
workers=${3:-6}
test -s checkpoints/PASSED && test -s checkpoints/GATE_READBACK.txt
sha256sum -c --quiet checkpoints/PASSED
sha256sum -c --quiet checkpoints/frozen.sha256
sha256sum -c --quiet checkpoints/holdout.sha256
(
 flock -x 9
 date -Ins
 mkdir -p authentic/rows
 if [[ ! -s authentic/meta.csv ]];then
   official/gen "$archive/seeds" -v -d authentic/in >authentic/meta.csv
 fi
 python3 tests/case_identity.py "$archive/input" "$prior" authentic/meta.csv authentic/in
 date -Ins >authentic/start-time.txt
 for ((i=0;i<workers;++i));do
   taskset -c "$i" python3 tests/formal.py "$i" "$workers" >"authentic/rows/formal-$i.log" 2>&1 & jobs+=("$!")
 done
 r=0;for p in "${jobs[@]}";do wait "$p" || r=1;done
 [[ "$r" -eq 0 ]] || { tail -4 authentic/rows/*.log;exit 2; }
 python3 tests/audit_authentic.py "$archive" "$prior" authentic/rows authentic/in authentic/audit
 sha256sum authentic/audit/* >checkpoints/AUTHENTIC.sha256
 sha256sum -c --quiet checkpoints/AUTHENTIC.sha256
 date -Ins >authentic/end-time.txt
) 9>/workspace/shared/ahc-matched-benchmark.lock
