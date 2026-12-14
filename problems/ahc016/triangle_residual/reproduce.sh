#!/usr/bin/env bash
# bash reproduce.sh /path/to/tools/target/release /path/to/ahc-workspace output dev|holdout|standalone|test
set -euo pipefail
src="$(cd "$(dirname "$0")" && pwd)"
tools="$(realpath "$1")"
checkout="$(realpath "$2")"
mkdir -p "$3"
out="$(realpath "$3")"
suite="$4"
cpu=()
if [ -n "${CPU:-}" ]; then cpu=(--cpu "$CPU"); fi

case "$suite" in
  test)
    g++ -std=c++23 "$src/triangle_decoder_test.cpp" -o "$out/test"
    "$out/test"
    exit;;
  dev|holdout|standalone) ;;
  *) echo "unknown suite: $suite" >&2; exit 1;;
esac

cases="$src/$suite-cases.csv"
python3 "$src/generate.py" "$tools/gen" "$cases" "$out/inputs"

if [ "$suite" = standalone ]; then
  g++ -std=c++23 "$src/triangle_decoder.cpp" -o "$out/submit"
  python3 "$src/compare.py" "${cpu[@]}" --tester "$tools/tester" --replay "$tools/channel_replay" \
      --cases "$cases" --inputs "$out/inputs" --out "$out/standalone.csv" --arm "submit=$out/submit"
  exit
fi
tag=17d5f04c1837c2edec06ee64e33cb56d6213f5c6
mkdir -p "$out/archive"
git -C "$checkout" archive "$tag" problems/ahc016/main.cpp problems/ahc016/model-size.hpp \
    library/bernoulli-count-distribution.hpp scripts/bundle.py LICENSE | tar xf - -C "$out/archive"
(cd "$out/archive" && python3 scripts/bundle.py problems/ahc016/main.cpp -o "$out/archive.cpp")
g++ -std=c++23 -O3 "$out/archive.cpp" -o "$out/control"
g++ -std=c++23 -DAHC016_DIAG "$src/triangle_decoder.cpp" -o "$out/experimental"
python3 "$src/compare.py" "${cpu[@]}" --tester "$tools/tester" --replay "$tools/channel_replay" \
    --cases "$cases" --inputs "$out/inputs" --out "$out/$suite.csv" --arm "archive=$out/control" \
    --arm "experimental=$out/experimental" --paired --save "$out/transcripts"

