set -euo pipefail
taskset -pc 8 $$
python3 -B gap.py
g++ -std=gnu++23 tests/tilt.cpp -o build/test-tilt
build/test-tilt | tee checks/tilt.txt
g++ -std=gnu++23 -DPIVOT_LOG gaps.cpp -o build/gaps
k=7
for name in spacings spacing3 worst;do
 printf '#!/bin/sh\nexec "$(dirname "$0")/gaps" %s\n' "$k" > build/$name
 chmod +x build/$name
 k=$((k+1))
done
python3 run.py A gap-A spacings spacing3 worst
python3 compare.py dev-A gap-A --active all --ref release
