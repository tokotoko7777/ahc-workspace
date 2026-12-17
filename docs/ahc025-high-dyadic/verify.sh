#!/usr/bin/env bash
set -euo pipefail
mkdir -p build
for t in sites order lattice; do
  g++ -std=gnu++23 "tests/$t.cpp" -o "build/$t-test"
  "build/$t-test"
done
for e in hinge order; do
  g++ -std=gnu++23 "examples/$e.cpp" -o "build/$e-example"
  "build/$e-example"
done
for x in solver incumbent oldwork; do
  g++ -std=gnu++23 "$x.cpp" -o "build/$x"
done
if test -e build/base;then cmp build/incumbent build/base || echo "Build differs from original machine.";fi
