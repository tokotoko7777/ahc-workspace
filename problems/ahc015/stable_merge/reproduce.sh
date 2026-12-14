#!/usr/bin/env bash
# bash reproduce.sh /path/to/tools/target/release /path/to/ahc-workspace out dev|holdout|alternate|standalone|test|cut-primary|cut-alt
set -euo pipefail
src="$(cd "$(dirname "$0")" && pwd)"
tools="$(realpath "$1")"
checkout="$(realpath "$2")"
mkdir -p "$3"
out="$(realpath "$3")"
suite="$4"
cpu=()
if [ -n "${CPU:-}" ]; then cpu=(--cpu "$CPU"); fi
if [ "$suite" = test ]; then
  g++ -std=c++23 "$src/stable_merge_test.cpp" -o "$out/test"
  "$out/test"
  exit
fi
tag=3cbfb52d69faa1f03318633c1289710bbb7b4ec4
case "$suite" in
  dev|holdout|standalone|cut-primary|cut-alt) seeds="$src/$suite-seeds.txt";;
  alternate) seeds="$src/holdout-seeds.txt";;
  *) echo "unknown suite: $suite" >&2; exit 1;;
esac
mkdir -p "$out"/{inputs,archive}
(cd "$out/inputs" && "$tools/gen" "$seeds")
args=("${cpu[@]}" --vis "$tools/vis" --seeds "$seeds" --inputs "$out/inputs/in")
if [ "$suite" = standalone ]; then
  g++ -std=c++23 "$src/stable_merge.cpp" -o "$out/submit"
  python3 "$src/compare.py" "${args[@]}" --out "$out/standalone.csv" --arm "submit=$out/submit"
  exit
fi
code="$src/stable_merge.cpp"
salt=150091ULL
if [ "$suite" = alternate ] || [ "$suite" = cut-alt ]; then salt=153777817ULL; fi
if [ "$suite" = cut-primary ] || [ "$suite" = cut-alt ]; then
  sed 's/milliseconds(15)/milliseconds(45)/' "$code" > "$out/diagnostic.cpp"
  code="$out/diagnostic.cpp"
fi
g++ -std=c++23 -DAHC015_DIAG "-DAHC015_SALT=$salt" -DAHC015_USE_JOIN=0 "$code" -o "$out/control"
g++ -std=c++23 -DAHC015_DIAG "-DAHC015_SALT=$salt" "$code" -o "$out/merge"
related=()
if [ "$suite" = dev ] || [ "$suite" = holdout ]; then
  git -C "$checkout" archive "$tag" problems/ahc015/main.cpp library/small-grid-bit-flood.hpp scripts/bundle.py LICENSE | tar xf - -C "$out/archive"
  (cd "$out/archive" && python3 scripts/bundle.py problems/ahc015/main.cpp -o "$out/archive.cpp")
  if [ "$suite" = dev ]; then
    g++ -std=c++23 -O3 "$out/archive.cpp" -o "$out/archived"
    related=(--arm "archived=$out/archived" --identical control,archived)
  else
    python3 "$src/expand_archive.py" "$out/archive.cpp" "$out/archive40.cpp"
    g++ -std=c++23 -O3 "$out/archive40.cpp" -o "$out/archived40"
    related=(--arm "archived40=$out/archived40")
  fi
fi
python3 "$src/compare.py" "${args[@]}" --out "$out/$suite.csv" --save "$out/actions" \
  --arm "control=$out/control" --arm "merge=$out/merge" "${related[@]}"
if [ "$suite" = holdout ]; then
  PYTHONDONTWRITEBYTECODE=1 python3 "$src/event_audit.py" --seeds "$seeds" \
    --inputs "$out/inputs/in" --outputs "$out/actions" --out "$out/realized-gates.csv"
fi

