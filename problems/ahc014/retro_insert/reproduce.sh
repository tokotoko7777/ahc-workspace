#!/usr/bin/env bash
# Usage: bash reproduce.sh <official tools target/release> <AHC workspace> <output-dir> <suite>
set -euo pipefail
src="$(cd "$(dirname "$0")" && pwd)"
toolbin="$(realpath "$1")"
checkout="$(realpath "$2")"
mkdir -p "$3"
out="$(realpath "$3")"
suite="$4"
cpu=()
if [ -n "${CPU:-}" ]; then cpu=(--cpu "$CPU"); fi
tag=b56da5cc4b1c38a5cd7cc4a9a8f90e7661ddb857

if [ "$suite" = "fixtures" ]; then
    g++ -std=c++23 "$src/retro_test.cpp" -o "$out/retro_test"
    "$out/retro_test"
    python3 "$src/fixture_check.py" "$toolbin/vis"
    exit
fi
if [ "$suite" = "standalone" ]; then
    seeds="$src/standalone-seeds.txt"
else
    seeds="$src/$suite-seeds.txt"
    if [ "$suite" = "fixed" ]; then seeds="$src/dev-seeds.txt"; fi
fi
mkdir -p "$out"/{archive,inputs}
(cd "$out/inputs" && "$toolbin/gen" "$seeds")
args=("${cpu[@]}" --vis "$toolbin/vis" --seeds "$seeds" --inputs "$out/inputs/in")

if [ "$suite" = "standalone" ] || [ "$suite" = "fixed" ]; then
    patch -s -o "$out/retro_fast.cpp" "$src/retro_insert.cpp" < "$src/speed.patch"
fi
if [ "$suite" = "standalone" ]; then
    g++ -std=c++23 "$src/retro_insert.cpp" -o "$out/retro"
    g++ -std=c++23 "$out/retro_fast.cpp" -o "$out/retro_fast"
    python3 "$src/compare.py" "${args[@]}" --out "$out/standalone-smoke.csv" \
        --arm "standalone=$out/retro" --arm "standalone_fast=$out/retro_fast"
    exit
fi

git -C "$checkout" archive "$tag" problems/ahc014/main.cpp problems/ahc014/cascade-regrowth.hpp \
    library/square-lattice-line-bits.hpp scripts/bundle.py LICENSE | tar xf - -C "$out/archive"
(cd "$out/archive" && python3 scripts/bundle.py problems/ahc014/main.cpp -o "$out/old.cpp")
if [ "$suite" = "fixed" ]; then
    sed 's/trial=0; Clock::now()<stop/trial=0; trial<64 \&\& Clock::now()<stop/; s/milliseconds(AHC014_MS)/seconds(60)/' \
        "$out/old.cpp" > "$out/archived_fixed.cpp"
    { printf '%s\n' '#pragma GCC optimize("O3")'; cat "$out/archived_fixed.cpp"; } > "$out/pragma_fixed.cpp"
    python3 - "$out" <<'PY'
from pathlib import Path
import sys
d=Path(sys.argv[1]);a=(d/'archived_fixed.cpp').read_text();b=(d/'retro_fast.cpp').read_text()
delim='#ifndef AHC014_NO_MAIN'
prefix=b[:b.index(delim)].replace('trial=0; Clock::now()<stop;','trial=0; trial<64 && Clock::now()<stop;')
(d/'fast_fixed.cpp').write_text(prefix+a[a.index(delim):])
PY
    g++ -std=c++23 -O3 -DAHC014_STATS "$out/archived_fixed.cpp" -o "$out/archived_fixed"
    g++ -std=c++23 -DAHC014_STATS "$out/pragma_fixed.cpp" -o "$out/pragma_fixed"
    g++ -std=c++23 -DAHC014_STATS "$out/fast_fixed.cpp" -o "$out/fast_fixed"
    python3 "$src/compare.py" "${args[@]}" --out "$out/fixed.csv" --save "$out/fixed" \
        --arm "archive=$out/archived_fixed" --arm "pragma=$out/pragma_fixed" --arm "pragma_fast=$out/fast_fixed"
    for f in "$out/fixed/archive/"*.txt; do
        cmp "$f" "$out/fixed/pragma/$(basename "$f")"
        cmp "$f" "$out/fixed/pragma_fast/$(basename "$f")"
    done
    exit
fi

g++ -std=c++23 -DAHC014_INSPECT "$src/retro_insert.cpp" -o "$out/inspect"
case "$suite" in
    dev)
        g++ -std=c++23 -O3 -DAHC014_MS=4270 -DAHC014_STATS "$out/old.cpp" -o "$out/frozen"
        python3 "$src/compare.py" "${args[@]}" --out "$out/frozen.csv" --save "$out/frozen-output" \
          --arm "frozen4270=$out/frozen"
        frozen="$out/frozen-output/frozen4270"
        ;;
    holdout)
        g++ -std=c++23 -O3 -DAHC014_STATS "$out/old.cpp" -o "$out/standard"
        g++ -std=c++23 -O3 -DAHC014_STATS "$src/retro_insert.cpp" -o "$out/retro"
        sed 's/milliseconds(4810)/milliseconds(4550)/' "$out/old.cpp" > "$out/cascade.cpp"
        g++ -std=c++23 -O3 -DAHC014_CASCADE_DIAGNOSTIC "$out/cascade.cpp" -o "$out/cascade"
        python3 "$src/compare.py" "${args[@]}" --out "$out/holdout-time.csv" --save "$out/full-output" \
          --arm "archive=$out/standard" --arm "retro=$out/retro" --arm "cascade=$out/cascade"
        frozen="$out/full-output/archive"
        ;;
    *) echo "unknown suite $suite" >&2;exit 1;;
esac
python3 "$src/compare.py" "${args[@]}" --out "$out/$suite-keep.csv" \
    --frozen "$frozen" --arm "append=$out/inspect" --arm "retro=$out/inspect"

