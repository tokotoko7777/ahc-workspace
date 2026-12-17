set -euo pipefail
cd "$(dirname "$0")"
taskset -pc 8 $$
arm="$1";control="$2"
cd ..
python3 extra-research/high/release.py --arm "$arm" --out high-transfer/solver.cpp
python3 extra-research/high/control.py --fixed "$control" --out high-transfer/oldwork.cpp
cd high-transfer
g++ -std=gnu++23 solver.cpp -o build/solver
g++ -std=gnu++23 oldwork.cpp -o build/oldwork
python3 run.py A A-static solver --cpu 8
python3 run.py B B-static solver --cpu 8
python3 freeze.py "$arm" "$control"
