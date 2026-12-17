#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
for name in "$@";do
 g++ -std=gnu++23 -DAHC045_LATE_AUDIT -DIR_AUDIT -DIQ_AUDIT -DAHC045_DIAGNOSTIC -DQFLOW_AUDIT "src/$name.cpp" -o "bin/$name"
done
