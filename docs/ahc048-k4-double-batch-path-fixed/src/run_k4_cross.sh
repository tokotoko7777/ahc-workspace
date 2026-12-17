#!/usr/bin/env bash
set -euo pipefail
g=(run/k4-cross-nat run/k4-cross-wide run/k4-cross-short)
if [[ ${1:-} == prepare ]]; then
 python3 stage/cases.py "${g[0]}" k4-cross-nat --count 2 --K 4
 python3 stage/cases.py "${g[1]}" k4-cross-wide --count 2 --K 4 --T 16000 --D 6300
 python3 stage/cases.py "${g[2]}" k4-cross-short --count 2 --K 4 --T 4000
 sha256sum stage/{K4_CROSS_FIXED_PROTOCOL.md,K4_DOUBLE_PATH_IDEA.md,k4_cross_fixture.cpp,path_cross48.hpp,unit_path_cross.cpp,unit_path.cpp,check_k4_cross.py,run_k4_cross.sh,tetra48.hpp,strip48.hpp,strip_path.hpp,batch_lane.hpp,replay.py,render_replay.py} run/early_solver.cpp bin/{k4_cross_fixture,unit_path_cross,tetra48_tape} official/tools/target/release/{gen,vis} "${g[@]/%//meta.csv}" >stage/k4-cross-frozen.sha256
 exit
fi
sha256sum -c stage/k4-cross-frozen.sha256
taskset -c 6 bin/unit_path_cross
taskset -c 6 python3 -u stage/check_k4_cross.py run/k4-cross6 "${g[@]}"
