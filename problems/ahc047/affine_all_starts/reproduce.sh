#!/usr/bin/env bash
set -euo pipefail
[[ $# == 2 ]]
root="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$1"
cd "$1"
work="$PWD"
cpu="$2"
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
if [[ ! -f official.zip ]]; then
  curl -fsSL --retry 2 https://img.atcoder.jp/ahc047/cHmFekjC.zip -o official.zip
fi
printf '%s  %s\n' f02fae4dd6f9a811d269e28e4338d349ded5e7bb2539a6fea21b568a48ef223c official.zip | sha256sum -c -
if [[ ! -f tools/Cargo.toml ]]; then unzip -q official.zip; fi
(cd tools && cargo build --locked --release --bin gen --bin vis)
gen="$work/tools/target/release/gen"
vis="$work/tools/target/release/vis"
cxx="${CXX:-g++}"
"$cxx" -std=c++23 "$root/unit_affine.cpp" -o unit
"$cxx" -std=c++23 "$root/perf_real.cpp" -o perf_real
"$cxx" -std=c++23 "$root/incumbent.cpp" -o saved
for spec in fixed:0 starts:1 scalar_control:2 fixed_shortlist:4; do
  audit=
  [[ "${spec%:*}" != starts ]] || audit=-DAHC047_AUDIT
  "$cxx" -std=c++23 -DAHC047_ARM="${spec#*:}" -DAHC047_DIAGNOSTIC $audit "$root/legacy_rerank_study.cpp" -o "${spec%:*}"
done
for spec in control:2 shortlist:3 fast_fixed:5; do
  "$cxx" -std=c++23 -DAHC047_ARM="${spec#*:}" -DAHC047_DIAGNOSTIC "$root/affine_shortlist_study.cpp" -o "${spec%:*}"
done
sed 's/^#define AHC047_ARM 3$/#define AHC047_ARM 2/' "$root/legacy_rerank_study.cpp" > bare_scalar.cpp
"$cxx" -std=c++23 bare_scalar.cpp -o bare_scalar
"$cxx" -std=c++23 "$root/final_solver.cpp" -o bare_control
"$cxx" -std=c++23 "$root/affine_shortlist_study.cpp" -o bare_shortlist
taskset -c "$cpu" ./unit | tee unit.txt
for split in dev holdout bare; do
  "$gen" "$root/$split-seeds.txt" -d "$split-in" -v > "$split-input.csv"
done
run() {
  local phase="$1" cases="$2"
  shift 2
  taskset -c "$cpu" python3 "$root/benchmark.py" "$vis" "$cases-in" "$cases-input.csv" "$phase" "$@"
}
run fixed-dev dev saved=saved fixed=fixed starts=starts fixed_shortlist=fixed_shortlist
args=()
for i in {0000..0009}; do args+=(dev-in/"$i".txt fixed-dev/"$i".fixed); done
taskset -c "$cpu" ./perf_real "${args[@]}" | tee model-speed.txt
run time-dev dev control=control shortlist=shortlist fast_fixed=fast_fixed
run holdout holdout fast_fixed=fast_fixed starts=starts scalar_control=scalar_control control=control shortlist=shortlist
run bare bare saved=saved scalar_control=bare_scalar control=bare_control shortlist=bare_shortlist
python3 "$root/compare.py" {fixed-dev,time-dev,holdout,bare}/results.csv {fixed-dev,holdout}/pool.csv
