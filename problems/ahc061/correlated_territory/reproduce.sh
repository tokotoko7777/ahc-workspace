#!/usr/bin/env bash
set -euo pipefail
# bash reproduce.sh /path/to/unzipped/tools /path/to/new/output [quick|full|final]
p=$(cd "$(dirname "$0")" && pwd)
tools=$(cd "${1:?official tools path}" && pwd)
out=${2:?new output directory}
mode=${3:-quick}
case "$mode" in quick|full|final) ;; *) exit 2;; esac
mkdir "$out"; out=$(cd "$out" && pwd)
if [[ ! -x "$tools/target/release/gen" || ! -x "$tools/target/release/tester" ]]; then
  (cd "$tools" && cargo build --release --locked --bin gen --bin tester)
fi
pin=()
if [[ -n "${AHC061_CPU:-}" ]];then pin=(taskset -c "$AHC061_CPU");fi
g(){ "${CXX:-g++}" -std=c++23 "$@"; }
b(){ local name="$1";shift; "${pin[@]}" python3 "$p/bench.py" "$tools" "$out" "$out/$name.csv" "$@"; }
python3 "$p/generate.py" "$out/solver.cpp"
cmp "$p/solver.cpp" "$out/solver.cpp"
g -O3 "$p/prior.cpp" -o "$out/old"
g "$out/solver.cpp" -o "$out/candidate"
if [[ "$mode" == final ]];then
  curl -fsSLo "$out/seeds" https://img.atcoder.jp/ahc061/seeds.txt
  curl -fsSLo "$out/metadata" https://img.atcoder.jp/ahc_standings/ahc061/input.csv
  curl -fsSLo "$out/historical" https://img.atcoder.jp/ahc_standings/ahc061/result.csv
  "$tools/target/release/gen" "$out/seeds" -d "$out/official_cases"
  python3 "$p/final_audit.py" "$out/seeds" "$out/metadata" "$out/historical" "$out/official_cases" \
      "$tools/target/release/tester" "$out/candidate" "$out/old" "$out/audit" \
      --pool "${AHC061_JOBS:-1}" --cpus "${AHC061_AUDIT_CPUS:-}"
  exit 0
fi
g "$p/differential.cpp" -o "$out/diff"
g "$p/proposal/test.cpp" -o "$out/proposal_test"
"${pin[@]}" "$out/proposal_test" | tee "$out/proposal.txt"
"${pin[@]}" "$out/diff" | tee "$out/differential.txt"
if [[ "$mode" == quick ]];then
  b quick bare 2 old candidate
  python3 "$p/summarize.py" "$out/quick.csv"
  exit 0
fi
patch -s -o "$out/solver_v1.cpp" "$p/solver.cpp" < "$p/v1.patch"
(cd "$out"; printf '%s\n' '16c4238003feec2f15b9317065dafbd638ab018df08d56a964235b6b64da0b31  solver_v1.cpp' | sha256sum -c -)
g -DSTUDY "$out/solver_v1.cpp" -o "$out/search"
b dev dev 12 old clone:0 one:1,24,7 plain:2,24,7 geo:3,24,7 geo_low:4,24,7 geo_high:5,24,7 larger:5,44,10
g -DSTUDY "$p/solver.cpp" -o "$out/search"
b dev-budget dev 12 one750:1,2000,10,8,750 deep750:5,500,10,8,750 collide750:6,500,10,8,750 fixed:5,44,10,8,750 fast_fixed:6,44,10,8,750
b holdout holdout 24 old one750:1,2000,10,8,750 fixed:5,44,10,8,750 candidate
b alternate alternate 8 candidate alternate:6,44,10,8,750,809731
b bare bare 8 old candidate
b distributed distributed 50 old candidate
python3 "$p/summarize.py" "$out"/{dev,dev-budget,holdout,alternate,bare,distributed}.csv | tee "$out/summary.txt"
