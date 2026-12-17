#!/usr/bin/env bash
set -euo pipefail
g++ -std=c++23 stage/unit_path.cpp -o bin/unit_path
bin/unit_path | tee run/path-exact-unit.txt
g++ -std=c++23 stage/path_capacity.cpp -o bin/path_capacity
python3 stage/cases.py run/pathcap4 pathcap4 --count 1 --K 4 --T 16000 --D 700
python3 stage/cases.py run/pathcap13 pathcap13 --count 1 --K 13 --T 18000 --D 700
python3 stage/cases.py run/pathcap20 pathcap20 --count 1 --K 20 --T 18000 --D 400
sha256sum stage/{PATH_CAPACITY_PROTOCOL.md,unit_path.cpp,path_capacity.cpp,strip_path.hpp,strip48.hpp,batch_lane.hpp,check_path_capacity.py,render_replay.py} run/early_solver.cpp run/pathcap*/meta.csv >stage/path-capacity-frozen.sha256
sha256sum -c stage/path-capacity-frozen.sha256
python3 -u stage/check_path_capacity.py run/pathcapacity3 run/pathcap4 run/pathcap13 run/pathcap20
