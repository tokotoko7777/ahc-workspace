#!/usr/bin/env bash
set -eu
here=$(cd "$(dirname "$0")";pwd)
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
cp "$here"/tests/*.cpp "$w"
cp "$here/source/boundUpper.cpp" "$w/frontier-arm.cpp"
g++ -std=gnu++23 "$w/frontier.cpp" -o "$w/frontier"
g++ -std=gnu++23 "$w/fixed.cpp" -o "$w/fixed"
"$w/frontier"
for t in ring star;do for a in old new;do "$w/fixed" "$a" "$t";done;done
