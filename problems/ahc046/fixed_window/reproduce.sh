#!/usr/bin/env bash
set -euo pipefail
[[ $# == 2 ]]
root="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$1"
cd "$1"
work="$PWD"
cpu="$2"
if [[ ! -f official.zip ]]; then
  curl -fsSL --retry 2 https://img.atcoder.jp/ahc046/EuNd3uow.zip -o official.zip
fi
printf '%s  %s\n' e25c761f89d545bed344fcbddfed2dab282a524a67e064b4da3d5841efe51858 official.zip | sha256sum -c -
if [[ ! -f tools/Cargo.toml ]]; then unzip -q official.zip; fi
(cd tools && cargo build --locked --release --bin gen --bin vis)
gen="$work/tools/target/release/gen"
vis="$work/tools/target/release/vis"
cxx="${CXX:-g++}"
"$cxx" -std=c++23 "$root/unit_window.cpp" -o unit
taskset -c "$cpu" ./unit | tee unit.txt
for spec in warm:0 wide:1 patch:2 reference:3 hybrid:4; do
  "$cxx" -std=c++23 -DSK8_ARM="${spec#*:}" -DSK8_DEBUG "$root/window_hybrid_solver.cpp" -o "${spec%:*}"
done
"$cxx" -std=c++23 "$root/incumbent.cpp" -o bare_reference
"$cxx" -std=c++23 "$root/window_hybrid_solver.cpp" -o bare_hybrid
sed 's/^#define SK8_ARM 4$/#define SK8_ARM 1/' "$root/window_hybrid_solver.cpp" > bare_wide.cpp
"$cxx" -std=c++23 bare_wide.cpp -o bare_wide
for split in dev holdout bare; do
  "$gen" "$root/$split-seeds.txt" -d "$split-in" -v > "$split-input.csv"
done
run() {
  local phase="$1" cases="$2"
  shift 2
  taskset -c "$cpu" python3 "$root/benchmark.py" "$vis" "$cases-in" "$cases-input.csv" "$phase" "$@"
}
run dev dev reference=reference warm=warm wide=wide patch=patch
run hybrid-dev dev wide=wide hybrid=hybrid
run holdout holdout reference=reference warm=warm wide=wide patch=patch hybrid=hybrid
run bare bare reference=bare_reference wide=bare_wide hybrid=bare_hybrid
python3 "$root/compare.py" {dev,hybrid-dev,holdout,bare}/results.csv
