#!/usr/bin/env bash
set -euo pipefail
mkdir -p bin
name=$1; shift
g++ -std=gnu++23 -DAHC045_LATE_AUDIT -DIR_AUDIT -DIQ_AUDIT "$@" "src/$name.cpp" -o "bin/$name"
