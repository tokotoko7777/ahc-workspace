#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"/..
mkdir -p bin logs checkpoints results
python3 src/regenerate.py
for m in old_audit fast speed full nominee match;do bash build.sh "$m";done
g++ -std=gnu++23 tests/solver_time.cpp -o bin/solver_time
g++ -std=gnu++23 src/nominee.cpp -o bin/submit
python3 tests/reference.py
g++ -std=gnu++23 examples/prefix.cpp -o bin/example
bin/example
for test in test_prefix test_reask fixed bench_latent;do g++ -std=gnu++23 "tests/$test.cpp" -o "bin/$test";done
bin/test_prefix
bin/test_reask
if [[ ${1:-} == --development ]]; then
 for m in incumbent shadow wave witness twice broad broad_shadow scope diverse reserve fused reask reask_nop;do bash build.sh "$m";done
fi
