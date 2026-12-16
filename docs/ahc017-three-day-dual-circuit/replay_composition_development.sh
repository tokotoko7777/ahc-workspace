#!/usr/bin/env bash
set -euo pipefail
t="$PWD/official/tools/target/release"
python3 -B publication/bench_split.py "$t/gen" "$t/vis" run/independent official/seeds publication/excluded-prior.txt run/dev run/dev-composition.csv dev 12 old=run/frozen cache=run/cache B0=run/Bfrozen composed=run/B-confirm --core 2 --scorers 3,4,5,6,7,8 >run/dev-composition.log
cp run/dev-composition.csv publication/dev-composition.csv
python3 -B publication/summarize.py publication/dev-composition.csv --json publication/dev-composition.json
