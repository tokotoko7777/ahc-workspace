#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
[[ $# -eq 1 ]] || { echo "usage: $0 /path/to/fixed-stage" >&2; exit 2; }
BASE=$(realpath "$1")
mkdir -p run bin
cp "$BASE/frozen/strong.cpp" run/live-strong.cpp
cp "$BASE/stage/factor.inc" run/factor.inc
tar -xzf "$BASE/evidence/tapes.tar.gz" -C run
"${CXX:-g++}" -std=c++23 -Wno-subobject-linkage -I run stage/skip_dialogue.cpp -o bin/skip-dialogue
python3 stage/skip_dialogue.py run/skip-dialogue.tsv run/tape-factor-natural run/tape-factor-high12 run/tape-factor-high18 run/tape-shape-small2 run/tape-shape-small3
diff <(cut -f1-13 evidence/skip-dialogue.tsv) <(cut -f1-13 run/skip-dialogue.tsv)
