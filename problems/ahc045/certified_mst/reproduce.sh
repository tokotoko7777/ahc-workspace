#!/usr/bin/env bash
set -euo pipefail
[[ $# == 2 ]]
root="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$1"
work="$(cd "$1" && pwd)"
cpu="$2"
cd "$work"
if [[ ! -f official.zip ]]; then
  curl -fsSL --retry 2 https://img.atcoder.jp/ahc045/jOO09LxU_v2.zip -o official.zip
fi
printf '%s  %s\n' dfaab9fa13032ab4fd60211ac9194dbdfbaa416e0799d834bb75ac4551e47e03 official.zip | sha256sum -c -
if [[ ! -f tools/Cargo.toml ]]; then unzip -q official.zip; fi
(cd tools && cargo build --locked --release --bin gen --bin tester)
gen="$work/tools/target/release/gen"
tester="$work/tools/target/release/tester"
cxx="${CXX:-g++}"
"$cxx" -std=c++23 "$root/incumbent.cpp" -o baseline
for spec in 'old:0' 'extra:1' 'cert:2'; do
  "$cxx" -std=c++23 -DAHC045_ARM="${spec#*:}" -DAHC045_DIAGNOSTIC "$root/oracle_certificate_solver.cpp" -o "${spec%:*}"
done
"$cxx" -std=c++23 -DAHC045_CUT_FOCUS=0 -DAHC045_DIAGNOSTIC "$root/targeted_queries_solver.cpp" -o tailcontrol
"$cxx" -std=c++23 -DAHC045_DIAGNOSTIC "$root/targeted_queries_solver.cpp" -o tailfocus
"$cxx" -std=c++23 "$root/oracle_certificate_solver.cpp" -o bare_cert
"$cxx" -std=c++23 "$root/targeted_queries_solver.cpp" -o bare_focus
"$cxx" -std=c++23 "$root/unit_certificate.cpp" -o unit
taskset -c "$cpu" ./unit | tee unit.txt

bench() {
  local v="$1" manifest="$2" benchscript="$3"
  shift 3
  taskset -c "$cpu" python3 "$root/$benchscript" "$tester" "${manifest}-in" "${manifest}-input.csv" "$v" "$@"
}
for dataset in dev holdout bare focus-hold; do
  "$gen" "$root/$dataset-seeds.txt" -d "${dataset}-in" -v > "${dataset}-input.csv"
done
head -n 3 "$root/stress-seeds.txt" > stress-triplet.txt
tail -n 3 "$root/stress-seeds.txt" > stress-wide.txt
"$gen" stress-triplet.txt -d stress3-in -v --M 1 --L 3 --W 2500 > stress3-input.csv
"$gen" stress-wide.txt -d stress15-in -v --M 1 --L 15 --W 2500 > stress15-input.csv
for dataset in dev holdout; do
  bench "$dataset" "$dataset" benchmark_primary.py saved=baseline old=old extra=extra cert=cert
done
for dataset in dev focus-hold; do
  bench "query-$dataset" "$dataset" benchmark_focus.py standard=tailcontrol focused=tailfocus --prefix 0 --require-matched-count
done
for dataset in bare stress3 stress15; do
  bench "$dataset" "$dataset" benchmark.py saved=baseline cert=bare_cert focused=bare_focus --prefix 0 --require-matched-count
done
python3 "$root/compare.py" {dev,holdout,query-dev,query-focus-hold,bare,stress3,stress15}/results.csv
