#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")";pwd)
mkdir=$(mktemp -d)
trap 'rm -rf "$mkdir"' EXIT
g++ -std=gnu++23 "$here/source/fixed.cpp" -o "$mkdir/fixed"
g++ -std=gnu++23 "$here/source/routeFast.cpp" -o "$mkdir/candidate"
"$mkdir/fixed"
