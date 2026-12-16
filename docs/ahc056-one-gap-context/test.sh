#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")";pwd)
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
g++ -std=gnu++23 "$here/source/fixed2.cpp" -o "$w/fixed"
g++ -std=gnu++23 "$here/source/joinUnit.cpp" -o "$w/joinUnit"
"$w/fixed"
"$w/joinUnit"
