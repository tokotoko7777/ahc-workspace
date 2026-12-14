#!/usr/bin/env bash
# Usage: bash reproduce.sh /path/to/tools/target/release /path/to/ahc-workspace output-dir dev|holdout|fixed|smoke
set -euo pipefail
src="$(cd "$(dirname "$0")" && pwd)"
tools="$(realpath "$1")"
checkout="$(realpath "$2")"
mkdir -p "$3"
out="$(realpath "$3")"
suite="$4"
tag=7526fecad74457ce05f786e5127c4e45c0357203
mkdir -p "$out"/{old,inputs}
cpu=()
if [ -n "${CPU:-}" ]; then cpu=(--cpu "$CPU"); fi
g++ -std=c++23 "$src/bridge.cpp" -o "$out/bridge"
g++ -std=c++23 "$src/bridge_test.cpp" -o "$out/bridge_test"
"$out/bridge_test"

if [ "$suite" = "smoke" ]; then
    set="$src/system-smoke-seeds.txt"
    (cd "$out/inputs" && "$tools/gen" "$set")
    python3 "$src/compare.py" "${cpu[@]}" --seeds "$set" --inputs "$out/inputs/in" \
        --out "$out/standalone.csv" --vis "$tools/vis" --arm "bridge=$out/bridge"
    exit
fi

git -C "$checkout" archive "$tag" problems/ahc013/main.cpp library/dsu.hpp library/grid-line-occupancy64.hpp | tar xf - -C "$out/old"
original="$out/old/problems/ahc013/main.cpp"
if [ "$suite" = "fixed" ]; then
    set="$src/dev-seeds.txt"
    (cd "$out/inputs" && "$tools/gen" "$set")
    sed 's/milliseconds(900)/seconds(60)/; s/restart<12/restart<3/' "$original" > "$out/old/problems/ahc013/fixed.cpp"
    g++ -std=c++23 -O3 "$out/old/problems/ahc013/fixed.cpp" -o "$out/archive_fixed"
    g++ -std=c++23 -DAHC013_FIXED=1 -DAHC013_DIAG "$src/bridge.cpp" -o "$out/control_fixed"
    python3 "$src/compare.py" "${cpu[@]}" --seeds "$set" --inputs "$out/inputs/in" \
        --out "$out/fixed-v2.csv" --vis "$tools/vis" \
        --arm "archive_fixed=$out/archive_fixed" --arm "control_fixed_v2=$out/control_fixed" --identical archive_fixed,control_fixed_v2
    patch -R -s --output="$out/bridge_v1.cpp" "$src/bridge.cpp" < "$src/speed-v1-to-v2.patch"
    g++ -std=c++23 -DAHC013_FIXED_BRIDGE=1 -DAHC013_DIAG "$out/bridge_v1.cpp" -o "$out/bridge_fixed_v1"
    g++ -std=c++23 -DAHC013_FIXED_BRIDGE=1 -DAHC013_DIAG "$src/bridge.cpp" -o "$out/bridge_fixed_v2"
    python3 "$src/compare.py" "${cpu[@]}" --seeds "$set" --inputs "$out/inputs/in" \
        --out "$out/fixed-bridge.csv" --vis "$tools/vis" \
        --arm "bridge_fixed_v1=$out/bridge_fixed_v1" --arm "bridge_fixed_v2=$out/bridge_fixed_v2" --identical bridge_fixed_v1,bridge_fixed_v2
    exit
fi

case "$suite" in
   dev|holdout) set="$src/$suite-seeds.txt";;
   *) echo "unexpected suite: $suite" >&2; exit 1;;
esac
(cd "$out/inputs" && "$tools/gen" "$set")
sed 's/milliseconds(900)/milliseconds(2550)/; s/restart<12/restart<100000/' "$original" > "$out/old/problems/ahc013/time2550.cpp"
g++ -std=c++23 -O3 "$out/old/problems/ahc013/time2550.cpp" -o "$out/archive_2550"
g++ -std=c++23 -DAHC013_DIAG -DAHC013_MODE=1 "$src/bridge.cpp" -o "$out/control"
g++ -std=c++23 -DAHC013_DIAG "$src/bridge.cpp" -o "$out/bridge_diag"
extra=()
if [ "$suite" = "holdout" ]; then
    g++ -std=c++23 -O3 "$original" -o "$out/archive"
    extra=(--arm "archived_900=$out/archive")
fi
python3 "$src/compare.py" "${cpu[@]}" --seeds "$set" --inputs "$out/inputs/in" \
    --out "$out/$suite-v2.csv" --vis "$tools/vis" \
    --arm "adjacent_2550=$out/control" --arm "bridge_2550=$out/bridge_diag" --arm "archived_2550=$out/archive_2550" "${extra[@]}"

