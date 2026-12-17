set -euo pipefail
taskset -pc 8 $$
g++ -std=gnu++23 tests/polar.cpp -o build/polar
build/polar |tee checks/synthetic.txt
for i in 0 1 2;do
 g++ -std=gnu++23 -DMODE=$i -DBRANCH=1 study.cpp -o build/polar$i
done
g++ -std=gnu++23 -DMODE=0 -DBRANCH=0 study.cpp -o build/once
