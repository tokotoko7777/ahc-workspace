#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p bin
g++ -std=gnu++23 src/frozen14.cpp -o bin/old14 &
g++ -std=gnu++23 src/frozen-hard.cpp -o bin/hard &
g++ -std=gnu++23 src/frozen-dense6.cpp -o bin/dense6 &
g++ -std=gnu++23 src/frozen-dense6-shadow.cpp -o bin/shadow &
g++ -std=gnu++23 src/score_fast.cpp -o bin/independent &
for job in $(jobs -p); do wait "$job"; done
