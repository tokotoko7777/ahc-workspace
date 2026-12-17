#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
for arm in "$@";do
 taskset -c "${AHC_CPU:-7}" g++ -std=gnu++23 -DAHC045_LATE_AUDIT -DIR_AUDIT -DIQ_AUDIT -DAHC045_DIAGNOSTIC -DQFLOW_AUDIT -DANCHOR_AUDIT "src/$arm.cpp" -o "bin/$arm"
done
