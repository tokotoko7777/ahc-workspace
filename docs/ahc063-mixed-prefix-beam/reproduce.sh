#!/usr/bin/env bash
# bash reproduce.sh /path/to/unzipped/tools /path/to/new/output [quick|full|final]
set -euo pipefail
p=$(cd "$(dirname "$0")" && pwd)
tools=$(cd "${1:?official tools path}" && pwd)
out=${2:?new output directory}
mode=${3:-quick}
case "$mode" in quick|full|final) ;; *) exit 2;; esac
mkdir "$out";out=$(cd "$out" && pwd)
if [[ ! -x "$tools/target/release/gen" || ! -x "$tools/target/release/vis" ]];then
  (cd "$tools" && cargo build --release --locked --bin gen --bin vis)
fi
pin=()
if [[ -n "${AHC063_CPU:-}" ]];then pin=(taskset -c "$AHC063_CPU");fi
g(){ "${CXX:-g++}" -std=c++23 "$@"; }
b(){ local name="$1";shift; "${pin[@]}" python3 "$p/bench.py" "$tools" "$out" "$out/$name.csv" "$@"; }
python3 "$p/generate.py" "$out/solver.cpp"
cmp "$p/solver.cpp" "$out/solver.cpp"
g -O3 "$p/prior.cpp" -o "$out/old"
g "$out/solver.cpp" -o "$out/candidate"
if [[ "$mode" == final ]];then
  curl -fsSLo "$out/seeds" https://img.atcoder.jp/ahc063/seeds.txt
  curl -fsSLo "$out/metadata" https://img.atcoder.jp/ahc_standings/ahc063/input.csv
  curl -fsSLo "$out/historical" https://img.atcoder.jp/ahc_standings/ahc063/result.csv
  "$tools/target/release/gen" "$out/seeds" -d "$out/official_cases"
  python3 "$p/final_audit.py" "$out/seeds" "$out/metadata" "$out/historical" "$out/official_cases" \
      "$tools/target/release/vis" "$out/old" "$out/candidate" "$out/audit" \
      --jobs "${AHC063_JOBS:-1}" --cpus "${AHC063_AUDIT_CPUS:-}"
  python3 "$p/check_rank_rows.py" "$out/historical" "$out/audit" "$out/audit/final-summary.json"
  exit 0
fi
g "$p/differential.cpp" -o "$out/diff"
"${pin[@]}" "$out/diff" | tee "$out/differential.txt"
g "$p/simulator_speed.cpp" -o "$out/speed"
"${pin[@]}" "$out/speed" | tee "$out/simulator_speed.txt"
if [[ "$mode" == quick ]];then
  b smoke bare 2 old candidate
  python3 "$p/summarize.py" "$out/smoke.csv"
  exit 0
fi
for v in 1 2;do patch -s -o "$out/v$v.cpp" "$p/solver.cpp" < "$p/v$v.patch";done
(cd "$out";printf '%s\n' \
  'fab7ee4a525adf99592e891ec7dd23117af789afae5f341ce5207945343fdf13  v1.cpp' \
  '1c45f9d8b08dbe58cf4804ae295ef45199b20e4661147340567fd8ea898e5d8e  v2.cpp' | sha256sum -c -)
g -DSTUDY "$out/v1.cpp" -o "$out/search"
b dev dev 12 old clone:0,400 equal:1,400 one:2,400,24 direction:3,400,24 bite:4,400,24,9
g -DSTUDY "$out/v2.cpp" -o "$out/search"
b dev2 dev 12 equal:1,440 errors:5,440,24,9 suffix:6,440,24,9 divers:7,440,48,9
g -DSTUDY "$p/solver.cpp" -o "$out/search"
b dev3 dev 12 old equal:1,850 mixed:5,850,48,9 divers:7,850,48,9 mend:8,850,48,9
b holdout holdout 24 old equal:1,850 mixed:5,850,48,9 candidate mend:8,850,48,9
b alternate alternate 8 candidate other_rng:7,850,48,9,718031
b bare bare 8 old candidate
b distributed distributed 50 old candidate
python3 "$p/summarize.py" "$out"/{dev,dev2,dev3,holdout,alternate,bare,distributed}.csv
