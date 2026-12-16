#!/usr/bin/env bash
set -eu
here=$(cd "$(dirname "$0")";pwd)
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
cp "$here"/tests/*.cpp "$w"
cp "$here/source/shadow.cpp" "$w/submitted-arm.cpp"
cp "$here/source/joinShadow.cpp" "$w/joined-arm.cpp"
g++ -std=gnu++23 "$w/check.cpp" -o "$w/check"
g++ -std=gnu++23 "$w/join.cpp" -o "$w/join"
"$w/check"
"$w/join"
