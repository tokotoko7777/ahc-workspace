#!/usr/bin/env bash
# Use a fresh output directory. Official tools are external to the archive.
set -euo pipefail
p=$(cd "$(dirname "$0")" && pwd)
tools=$(cd "${1:?path to the extracted official tools directory}" && pwd)
out=${2:?path to a new output directory}
mode=${3:-quick}
case "$mode" in quick|full) ;; *) exit 2;; esac
mkdir "$out"
out=$(cd "$out" && pwd)
mkdir "$out/results"
if [[ ! -x "$tools/target/release/gen" || ! -x "$tools/target/release/vis" ]]; then
  (cd "$tools" && cargo build --release --locked --bin gen --bin vis)
fi
pin=()
if [[ -n "${AHC059_CPU:-}" ]];then pin=(taskset -c "$AHC059_CPU");fi
g(){ "${CXX:-g++}" -std=c++23 "$@"; }
b(){ local file="$1"; shift; "${pin[@]}" python3 "$p/bench.py" "$tools" "$out" "$out/results/$file.csv" "$@"; }
g "$p/prior.cpp" -o "$out/old-plain"
g -O3 "$p/prior.cpp" -o "$out/old"
g "$p/solver.cpp" -o "$out/plain"
g "$p/differential.cpp" -o "$out/diff"
g "$p/proposal/test.cpp" -o "$out/gaps"
"${pin[@]}" "$out/diff" | tee "$out/results/differential.txt"
"${pin[@]}" "$out/gaps" | tee "$out/results/gaps.txt"
if [[ "$mode" == quick ]];then
  b quick bare 2 old old-plain plain
  python3 "$p/summarize.py" "$out/results/quick.csv"
  exit 0
fi
for v in 1 2; do
  patch -s -o "$out/v$v.cpp" "$p/solver.cpp" < "$p/v$v.patch"
done
(cd "$out" && printf '%s\n' \
  'd034aaea1bf917b70e2ab311327454a44e2882a9965420772265025b2b035861  v1.cpp' \
  '4bf5fd2f770c8d5e5f0e9891aa2365189e425f0b5cc33d8681d23d678c3914ed  v2.cpp' | sha256sum -c -)
g -DSTUDY "$out/v1.cpp" -o "$out/search"
# Replay builds against V1 in the first development run only.
cp "$p/replay.cpp" "$out/replay.cpp"
cp "$out/v1.cpp" "$out/solver.cpp"
g "$out/replay.cpp" -o "$out/replay"
b dev dev 8 old old-plain warm_0 repeat_1 local_2 chain_3 relay_4=chain_3 relay_5=chain_3 relay_6=chain_3 relay_7=chain_3
g -DSTUDY "$out/v2.cpp" -o "$out/search"
b dev2 dev 8 fast_7 trade_8 restart_9
g -DSTUDY "$p/solver.cpp" -o "$out/search"
g -DSTUDY -DORDINARY_INLINE "$p/solver.cpp" -o "$out/search0"
g "$p/replay.cpp" -o "$out/replay"
b dev3 dev 8 trade_8 restart_9 rerank_10 reuse_11
b fixed-work dev 8 old warm_0 slow_3_1550_4800000 fast_3_1550_4800000
b holdout holdout 20 old repeat_1 local_2 chain_3 restart_9 reuse_11 relay_4=chain_3 relay_5=chain_3 relay_6=chain_3 relay_7=chain_3
b repeat repeat 8 restart_9_1550_0_809731 reuse_11_1550_0_809731
b bare bare 8 old-plain plain
b released released 50 old plain
python3 "$p/summarize.py" "$out"/results/*.csv | tee "$out/results/summary.txt"
