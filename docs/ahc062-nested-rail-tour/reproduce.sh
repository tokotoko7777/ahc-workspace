#!/usr/bin/env bash
# bash reproduce.sh /path/to/unzipped/tools /path/to/new/output [quick|full]
set -euo pipefail
p=$(cd "$(dirname "$0")" && pwd)
tools=$(cd "${1:?official tools path}" && pwd)
out=${2:?new output directory}
mode=${3:-quick}
case "$mode" in quick|full) ;; *) exit 2;; esac
mkdir "$out";out=$(cd "$out" && pwd)
if [[ ! -x "$tools/target/release/gen" || ! -x "$tools/target/release/vis" ]];then
  (cd "$tools" && cargo build --release --locked --bin gen --bin vis)
fi
pin=()
if [[ -n "${AHC062_CPU:-}" ]];then pin=(taskset -c "$AHC062_CPU");fi
g(){ "${CXX:-g++}" -std=c++23 "$@"; }
b(){ local name="$1";shift; "${pin[@]}" python3 "$p/bench.py" "$tools" "$out" "$out/$name.csv" "$@"; }
python3 "$p/generate.py" "$out/solver.cpp"
cmp "$p/solver.cpp" "$out/solver.cpp"
g -O3 "$p/prior.cpp" -o "$out/old"
g "$out/solver.cpp" -o "$out/candidate"
g "$p/differential.cpp" -o "$out/diff"
"${pin[@]}" "$out/diff" | tee "$out/differential.txt"
if [[ "$mode" == quick ]];then
  b smoke bare 2 old candidate
  python3 "$p/summarize.py" "$out/smoke.csv"
  exit 0
fi
for v in 1 2; do patch -s -o "$out/v$v.cpp" "$p/solver.cpp" < "$p/v$v.patch"; done
(cd "$out"; printf '%s\n' \
  '7c7f0daded71ab4fae9971b45f0eba629af03717d2fbfee7b3cd29e2ae2532e2  v1.cpp' \
  'ee8802bae99384006ff3ed2624d834f1913f34f6c1704ed7ad839e382bcb6ac5  v2.cpp' | sha256sum -c -)
g -DSTUDY "$out/v1.cpp" -o "$out/search2"
b dev dev 10 old clone:0 two:1,32,1200,950 four:4,32,1200,950 five:5,32,1200,950 eight:8,40,1200,950 ten:10,40,1200,950 buffer:101,32,1200,950 combo:100,32,1200,950
g -DSTUDY "$out/v2.cpp" -o "$out/search2"
b dev2 dev 8 clone:0 filter:104 two_fast:1,32,1600,1050 five_clean:102,32,1600,1050 five_3opt:103,32,1600,1050
g -DSTUDY "$p/solver.cpp" -o "$out/search2"
b dev3 dev 4 six:6,32,1600,1400 buffer2:101,32,1600,1400
b holdout holdout 20 old old_equal:1,32,2350,1200 five_clean:102,32,2350,1200 candidate
b bare bare 8 old candidate
b distributed distributed 50 old candidate
python3 "$p/summarize.py" "$out"/{dev,dev2,dev3,holdout,bare,distributed}.csv | tee "$out/summary.txt"
