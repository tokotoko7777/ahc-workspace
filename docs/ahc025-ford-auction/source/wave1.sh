set -euo pipefail
taskset -pc 8 $$
python3 -B make.py
python3 -B cohort.py A 60 --region eligible
for f in order replay;do
 g++ -std=gnu++23 tests/$f.cpp -o build/test-$f
 build/test-$f|tee checks/$f.txt
done
g++ -std=gnu++23 examples/order.cpp -o build/example
build/example|tee checks/example.txt
g++ -std=gnu++23 -DPIVOT_LOG study.cpp -o build/study
ln -s ../../d2-gate/build/solver build/base
k=1
for name in mimic release refine restart auction singles;do
 printf '#!/bin/sh\nexec "$(dirname "$0")/study" %s\n' "$k" > build/$name
 chmod +x build/$name
 k=$((k+1))
done
python3 run.py A dev-A base mimic release refine restart auction singles
python3 compare.py dev-A --active all
