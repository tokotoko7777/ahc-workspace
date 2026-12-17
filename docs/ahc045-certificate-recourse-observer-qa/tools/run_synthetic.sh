#!/usr/bin/env bash
set -euo pipefail
test "$#" -eq 3 && test "$3" = APPROVED_SYNTHETIC_ONLY
base="$(realpath "$1")"
observer="$(realpath "$2")"
here="$(cd "$(dirname "$0")/.." && pwd)"
cd "$here"
sha256sum -c FROZEN_INPUTS.sha256
(
  cd "$observer"
  sha256sum -c SHA256SUMS
)
test "$(sha256sum "$observer/SHA256SUMS" | cut -d' ' -f1)" = 9fe257e8975ffe70817c5e651eab8915c9627436af6f946fc2d1376d4aff8d6b
test "$(sha256sum "$base" | cut -d' ' -f1)" = 6f5e8ce44d5d88474de6b424514e6709e328abf8e949ad6df9157781933be5db
mkdir -p evidence/software
dest="$(pwd)/evidence"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
python3 -B "$observer/tools/make_overlay.py" --base "$base" --mode regression-reference --output "$tmp/reference.cpp"
python3 -B "$observer/tools/make_overlay.py" --base "$base" --mode regression-observe --output "$tmp/observed.cpp"
g++ -std=gnu++23 -I"$observer/include" "$tmp/reference.cpp" -o "$tmp/reference" >evidence/software/reference.out 2>evidence/software/reference.err
g++ -std=gnu++23 -I"$observer/include" -DAHC045_OBSERVE_ONLY "$tmp/observed.cpp" \
    "$observer/src/recourse_observer.cpp" -o "$tmp/observed" >evidence/software/observed.out 2>evidence/software/observed.err
g++ -std=gnu++23 -Wall -Wextra -Werror -I"$observer/include" "$observer/tests/observer_unit.cpp" \
    "$observer/src/recourse_observer.cpp" -o "$tmp/unit" >evidence/software/unit_build.out 2>evidence/software/unit_build.err
g++ -std=gnu++23 -Wall -Wextra -Werror -I"$observer/include" tests/capture_drop.cpp \
    "$observer/src/recourse_observer.cpp" -o "$tmp/drop" >evidence/software/drop_build.out 2>evidence/software/drop_build.err
{ g++ --version | head -1; python3 --version; } >evidence/software/toolchain.txt
(cd "$tmp";sha256sum reference.cpp observed.cpp reference observed unit drop) >evidence/software/binaries.sha256
"$tmp/unit" >evidence/software/unit.out 2>evidence/software/unit.err
"$tmp/drop" >evidence/software/drop.out 2>evidence/software/drop.err
cat evidence/software/unit.out evidence/software/drop.out
python3 -B tests/wire_compare.py --reference "$tmp/reference" --observer "$tmp/observed" \
    --frozen-helper "$observer/tests/paired_synthetic.py" --report-dir "$dest/wire" \
    --approved-synthetic-only >evidence/wire.out 2>evidence/wire.err
cat evidence/wire.out
