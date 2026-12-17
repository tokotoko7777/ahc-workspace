#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
[[ $# -eq 2 ]] || { echo "usage: $0 /path/to/gen /path/to/vis" >&2; exit 2; }
GEN=$(realpath "$1"); VIS=$(realpath "$2")
mkdir -p run/cases bin
python3 stage/build.py --base formal_baseline.cpp
"${CXX:-g++}" -std=c++23 -I run stage/fixed_old.cpp -o bin/fixed-old
"${CXX:-g++}" -std=c++23 -Wno-subobject-linkage -I run stage/corridor_profile_driver.cpp -o bin/corridor-profile
"$GEN" evidence/input/seeds.txt -d run/cases/in -v >run/cases/gen.csv
cmp evidence/input/gen.csv run/cases/gen.csv
( cd run/cases/in; sha256sum -c ../../../evidence/input/SHA256SUMS )
python3 stage/corridor_check.py run/cases run/check --only 12 --repeat 4 --vis "$VIS" --driver bin/corridor-profile
python3 stage/corridor_verify.py . run/check/result.tsv
