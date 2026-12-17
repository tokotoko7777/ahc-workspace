#!/usr/bin/env bash
# Prepared only. Execute only after separate parent approval; only synthetic fixtures.
set -euo pipefail
test "$#" -eq 2 && test "$2" = APPROVED_SYNTHETIC_ONLY
base="$(realpath "$1")"
here="$(cd "$(dirname "$0")/.." && pwd)"
cd "$here"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
python3 tools/make_overlay.py --base "$base" --mode regression-reference --output "$tmp/reference.cpp"
python3 tools/make_overlay.py --base "$base" --mode regression-observe --output "$tmp/observed.cpp"
g++ -std=gnu++23 -Iinclude "$tmp/reference.cpp" -o "$tmp/reference"
g++ -std=gnu++23 -Iinclude -DAHC045_OBSERVE_ONLY "$tmp/observed.cpp" src/recourse_observer.cpp -o "$tmp/observed"
g++ -std=gnu++23 -Wall -Wextra -Werror -Iinclude tests/observer_unit.cpp src/recourse_observer.cpp -o "$tmp/unit"
"$tmp/unit"
python3 tests/paired_synthetic.py --reference "$tmp/reference" --observer "$tmp/observed" --approved-artificial-regression
