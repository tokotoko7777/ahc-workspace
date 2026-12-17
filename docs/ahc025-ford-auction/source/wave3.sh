set -euo pipefail
taskset -pc 8 $$
python3 -B diagnostic.py A dev-A gap-A
python3 -B mixed.py
python3 -B cohort.py B 96 --region eligible
g++ -std=gnu++23 -DPIVOT_LOG mixed.cpp -o build/mixed
k=10
for name in joint wide early both;do
 printf '#!/bin/sh\nexec "$(dirname "$0")/mixed" %s\n' "$k" > build/$name
 chmod +x build/$name
 k=$((k+1))
done
python3 run.py A mixed-A wide joint early both
python3 compare.py dev-A gap-A mixed-A --active all --ref auction
python3 -B diagnostic.py A dev-A gap-A mixed-A
python3 run.py B dev-B base mimic release restart wide auction spacing3 joint early both
python3 compare.py dev-B --active all
python3 compare.py dev-B --active all --ref auction
python3 -B diagnostic.py B dev-B
date -u
