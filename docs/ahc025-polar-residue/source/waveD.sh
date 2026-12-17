set -euo pipefail
taskset -pc 8 $$
python3 direct_study.py
for i in 0 1 2;do
 g++ -std=gnu++23 -DD2_DIRECT_MID=$i direct.cpp -o build/mid$i
done
python3 run.py direct d2-mid mid0 mid1 mid2 |tee checks/dev-mid.log
