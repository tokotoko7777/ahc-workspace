#!/usr/bin/env bash
set -eu
src=$(cd "$(dirname "$0")";pwd)
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
cp "$src"/tests/*.cpp "$w"
cp "$src/source/projection.cpp" "$w/projection-arm.cpp"
cp "$src/source/compressed.cpp" "$w/compressed-arm.cpp"
cp "$src/source/proj-sign.cpp" "$w/signature-arm.cpp"
cp "$src/source/old.cpp" "$w/scoring-arm.cpp"
cp "$src/source/bounded.cpp" "$w/bounded-arm.cpp"
for x in project compact signature;do
 g++ -std=gnu++23 "$w/$x.cpp" -o "$w/$x"
 "$w/$x"
done
for x in scoring-arm bounded-arm;do
 g++ -std=gnu++23 "-DTEST_ARM_FILE=\"$x.cpp\"" "$w/fixed_score.cpp" -o "$w/fixed"
 "$w/fixed"
done
