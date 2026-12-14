#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(realpath -m "$1")"
if [[ -e "$root" ]]; then echo "choose a fresh directory" >&2; exit 2; fi
mkdir -p "$root"/{official,run}
pin=()
if [[ "$#" -eq 2 ]]; then pin=(taskset -c "$2"); fi
curl -fSsL https://img.atcoder.jp/ahc027/aPdjCUIZ_v2.zip -o "$root/official/tools.zip"
curl -fSsL https://img.atcoder.jp/ahc027/seeds.txt -o "$root/official/system_seeds.txt"
(
  cd "$root/official"
  sha256sum -c <<'S'
cb237468c91f8b4e7f27ffc5df26d8c4e9ffbeeee3d9d48b8cd91c2190fe63b2  tools.zip
cdea33a6050850bf1387e2191b802a1df7e43fcb969fd6c3bf9cbd96a4d790d7  system_seeds.txt
S
  unzip -q tools.zip
)
cargo build --locked --release --manifest-path "$root/official/tools/Cargo.toml" --bin gen --bin vis
g++ -std=c++23 "$here/incumbent.cpp" -o "$root/run/frozen"
for arm in old rejoin base fx_old fx_new bare; do
  case "$arm" in old) mode=0;; rejoin|bare) mode=1;; base) mode=2;; fx_old) mode=3;; fx_new) mode=4;; esac
  flags=(-DAHC027_MODE="$mode" -DAHC027_STATS)
  if [[ "$arm" == bare ]]; then flags=(); fi
  g++ -std=c++23 "${flags[@]}" "$here/splice.cpp" -o "$root/run/$arm"
done
g++ -std=c++23 "$here/test_seam.cpp" -o "$root/run/test_seam"
g++ -std=c++23 "$here/test_speed.cpp" -o "$root/run/test_speed"
"${pin[@]}" "$root/run/test_seam"
"${pin[@]}" python3 "$here/benchmark.py" "$root/official/tools" "$root/run" --generate-only
"${pin[@]}" python3 "$here/benchmark.py" "$root/official/tools" "$root/run"
tapes=()
for i in {0000..0007}; do
  tapes+=("$root/run/in/$i.txt" "$root/run/$i.txt.base.out")
done
"${pin[@]}" "$root/run/test_speed" "${tapes[@]}"
