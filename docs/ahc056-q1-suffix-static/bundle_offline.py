#!/usr/bin/env python3
"""Create a standalone offline verifier/chooser translation unit."""
from pathlib import Path
import sys

if len(sys.argv)!=2:
    raise SystemExit("usage: python3 bundle_offline.py <new cpp path>")
root=Path(__file__).resolve().parent
source=(root/"q1_endpoint.cpp").read_text().splitlines(keepends=True)
source=[line for line in source if line.strip() not in (
    '#pragma GCC optimize("O3")','#include "q1_suffix.hpp"')]
target=Path(sys.argv[1])
with target.open("x") as fp:
    fp.write('#pragma GCC optimize("O3")\n')
    fp.write((root/"q1_suffix.hpp").read_text())
    fp.write("\n")
    fp.writelines(source)
