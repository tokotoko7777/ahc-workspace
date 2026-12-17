#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ $# -ne 2 ]]; then
    echo "usage: $0 /absolute/path/to/official/gen /absolute/path/to/official/vis" >&2
    exit 2
fi
GEN=$(realpath "$1"); VIS=$(realpath "$2")
mkdir -p run bin
python3 stage/build.py --base formal_baseline.cpp
python3 stage/build_alias.py
python3 stage/pulse.py
CXX=${CXX:-g++}
build() { "$CXX" -std=c++23 -Wno-subobject-linkage -I run "stage/$1.cpp" -o "bin/$2"; }
build test test
build test_resize test-resize
build fixed_old fixed-old
build driver driver
build alias_driver alias-driver
build pulse_driver pulse-driver
build anchor_driver anchor-driver
build resize_driver resize-driver
build rigid rigid
bin/test
bin/test-resize
mkdir -p run/discover
"$GEN" evidence/input/seeds.txt -d run/discover/in -v > run/discover/gen.csv
cmp evidence/input/gen.csv run/discover/gen.csv
( cd run/discover/in; sha256sum -c ../../../evidence/input/SHA256SUMS )
python3 stage/fixed.py run/discover run/fixed-all --only 8 --count 512 --vis "$VIS"
python3 stage/fixed.py run/discover run/alias-pilot --only 8 --count 4 --vis "$VIS" --driver bin/alias-driver --arms alias-control alias-shadow alias-6 alias-8 alias-cap-6
python3 stage/fixed.py run/discover run/pulse-pilot --only 8 --count 3 --vis "$VIS" --driver bin/pulse-driver --arms pulse pulse-strong
python3 stage/fixed.py run/discover run/anchor-pilot --only 8 --count 3 --vis "$VIS" --driver bin/anchor-driver --arms anchor-empty anchor-near anchor-spread
python3 stage/fixed.py run/discover run/resize-pilot --only 8 --count 7 --vis "$VIS" --driver bin/resize-driver --arms resize-empty resize-unmapped resize-keep
printf 'case\taxis\tpalette\tstatic_bound\tpressure\tfull_columns\trigid_columns\tall_pairs\tstatic_rejected\tclosure_rejected\tpossible\n' >run/rigid.tsv
for path in run/discover/in/*.txt; do
    i=$(basename "$path" .txt)
    bin/rigid run/fixed-all/"$i".base.out <"$path" | sed "s/^/$i\t/" >>run/rigid.tsv
done
cmp evidence/rigid.tsv run/rigid.tsv
python3 stage/verify.py . --record run
