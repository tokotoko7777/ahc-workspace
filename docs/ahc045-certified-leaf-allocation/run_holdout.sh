#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
test -f checkpoints/FREEZE.md
sha256sum -c checkpoints/TERMINAL.sha256
test -f checkpoints/HELD_BIN.sha256
sha256sum -c checkpoints/HELD_BIN.sha256
tester=official/tools/target/release/tester
gen=official/tools/target/release/gen
python3 dev/make_holdout.py "$gen" hold_nat hold_150 hold_300 hold_375
mkdir -p held
for s in hold_nat hold_150 hold_300 hold_375;do
 taskset -c 0 python3 tests/validate_late.py "$tester" "dev/$s/in" "dev/$s/meta.csv" "held/$s.csv" candidate=bin/frozen old=bin/old more=bin/more shadow=bin/frozen_shadow greedy=bin/frozen_greedy --resume
done
python3 tests/gate.py held > held/gate.json
python3 tests/report.py held/hold_*.csv > held/by_case.json
