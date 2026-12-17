#!/usr/bin/env bash
set -euo pipefail
g=(run/k4-dual-nat run/k4-dual-wide run/k4-dual-boundary run/k4-dual-short run/k4-dual-edge run/k4-dual-other5 run/k4-dual-other13)
if [[ ${1:-} == prepare ]]; then
 python3 stage/cases.py run/k4-dual-nat-pool k4-dual-nat-pool --count 64 --K 4
 python3 stage/select_k4_dual_natural.py run/k4-dual-nat-pool "${g[0]}"
 python3 stage/cases.py "${g[1]}" k4-dual-wide --count 3 --K 4 --T 16000 --D 6300
 python3 stage/cases.py "${g[2]}" k4-dual-boundary --count 3 --K 4 --T 12004
 python3 stage/cases.py "${g[3]}" k4-dual-short --count 2 --K 4 --T 4000
 python3 stage/cases.py "${g[4]}" k4-dual-edge --count 2 --K 4 --T 12003
 python3 stage/cases.py "${g[5]}" k4-dual-other5 --count 1 --K 5 --T 16000
 python3 stage/cases.py "${g[6]}" k4-dual-other13 --count 1 --K 13 --T 16000
 sha256sum stage/{K4_DUAL_DEV_PROTOCOL.md,k4_dual.inc,mk_k4_dual.py,select_k4_dual_natural.py,cases.py,run_k4_dual.py,k4_dual_gate.py,run_k4_dual.sh,strip_path.hpp,path_cross48.hpp,tetra48.hpp,replay.py,render_replay.py} run/{render_only.cpp,k4_dual.cpp} bin/{render_only,k4_dual} official/tools/target/release/{gen,vis} run/k4-dual-nat-pool/{meta.csv,seeds.txt} "${g[@]/%//meta.csv}" >stage/k4-dual-frozen.sha256
 exit
fi
sha256sum -c stage/k4-dual-frozen.sha256
taskset -c 6 python3 -u stage/run_k4_dual.py run/k4-dual-dev18 "${g[@]}"
python3 stage/k4_dual_gate.py run/k4-dual-dev18
