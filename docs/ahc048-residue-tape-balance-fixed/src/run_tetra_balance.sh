#!/usr/bin/env bash
set -euo pipefail
d=run/tetra-balance9
g=(run/tetra-balance-nat run/tetra-balance-wide run/tetra-balance-short)
if [[ ${1:-} == prepare ]]; then
 python3 stage/cases.py "${g[0]}" tetra-balance-nat --count 4 --K 4
 python3 stage/cases.py "${g[1]}" tetra-balance-wide --count 3 --K 4 --T 64000 --D 700
 python3 stage/cases.py "${g[2]}" tetra-balance-short --count 2 --K 4 --T 4000 --D 1600
 sha256sum stage/{TETRA_BALANCE_PROTOCOL.md,qbatch_mask.hpp,tetra_balance.cpp,test_qbatch_mask.cpp,tetra48.hpp,tetra48_tape.cpp,batch_lane.hpp,run_tetra_balance.py,tetra_balance_gate.py,run_tetra_balance.sh} bin/{test_qbatch_mask,tetra_balance,tetra48_tape} "${g[@]/%//meta.csv}" >stage/tetra-balance-frozen.sha256
 exit
fi
sha256sum -c stage/tetra-balance-frozen.sha256
taskset -c 6 bin/test_qbatch_mask
taskset -c 6 python3 -u stage/run_tetra_balance.py "$d" "${g[@]}"
taskset -c 6 python3 stage/tetra_balance_gate.py "$d" "${g[@]}"
