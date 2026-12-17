#!/usr/bin/env bash
set -euo pipefail
g=(run/k4-lift-nat run/k4-lift-short run/k4-lift-expensive)
if [[ ${1:-} == prepare ]]; then
 python3 stage/cases.py "${g[0]}" k4-lift-nat --count 6 --K 4
 python3 stage/cases.py "${g[1]}" k4-lift-short --count 3 --K 4 --T 4000
 python3 stage/cases.py "${g[2]}" k4-lift-expensive --count 3 --K 4 --D 6300
 sha256sum stage/{K4_LIFT_PROTOCOL.md,k4_lift.inc,mk_k4_lift.py,run_k4_lift.py,k4_lift_gate.py,run_k4_lift.sh,strip_path.hpp,tetra48.hpp,replay.py,render_replay.py} run/{render_only.cpp,k4_lift.cpp} bin/{render_only,k4_lift} official/tools/target/release/{gen,vis} "${g[@]/%//meta.csv}" >stage/k4-lift-frozen.sha256
 exit
fi
sha256sum -c stage/k4-lift-frozen.sha256
taskset -c 6 python3 -u stage/run_k4_lift.py run/k4-lift-dev12 "${g[@]}"
python3 stage/k4_lift_gate.py run/k4-lift-dev12
