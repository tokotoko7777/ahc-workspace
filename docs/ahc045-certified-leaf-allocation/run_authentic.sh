#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
test -f checkpoints/GATE.PASSED
sha256sum -c checkpoints/TERMINAL.sha256
test "$(sha256sum official/seeds.txt | cut -d' ' -f1)" = e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618
cache=official/archive
gen=official/tools/target/release/gen
tester=official/tools/target/release/tester
mkdir -p "$cache" authentic/rows
if [[ ! -e "$cache/seeds" ]];then cp official/seeds.txt "$cache/seeds";fi
if [[ ! -f "$cache/input" ]];then curl -fsSL --connect-timeout 10 --max-time 80 https://img.atcoder.jp/ahc_standings/ahc045/input.csv -o "$cache/input";fi
if [[ ! -f "$cache/result" ]];then curl -fsSL --connect-timeout 10 --max-time 80 https://img.atcoder.jp/ahc_standings/ahc045/result.csv -o "$cache/result";fi
# Top three also checked in the current public rank JSON; this extra file is optional.
# The full historical numeric cohort and source of values is the distinct result CSV.
(cd "$cache";sha256sum -c <<'SUM'
e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618  seeds
aa651d583fb5c8ade1fee0bbf1a9715fee97ec3c4711c8c10c89502556f3bdf2  input
126880ede7e13358d79d5217c5c0fbcbd0d069bed868af1df62a3a93c38dcaaf  result
SUM
)
if [[ ! -f authentic/meta.csv ]];then "$gen" "$cache/seeds" -v -d authentic/in > authentic/meta.csv;fi
cmp authentic/meta.csv "$cache/input"
workers=${1:-7}
if [[ ! -f authentic/FROZEN.txt ]];then
  printf '%s\n' "$workers" > authentic/FROZEN.txt
  sha256sum bin/frozen "$tester" "$gen" src/frozen.cpp >> authentic/FROZEN.txt
fi
[[ "$(head -1 authentic/FROZEN.txt)" == "$workers" ]]
tail -n +2 authentic/FROZEN.txt | sha256sum -c
declare -a pids=()
for ((i=0;i<workers;++i)); do
    taskset -c "$i" python3 tests/validate_late.py "$tester" authentic/in authentic/meta.csv "authentic/rows/formal-$i.csv" candidate=bin/frozen --shards "$workers" --shard "$i" --resume > "authentic/rows/formal-$i.log" 2>&1 &
    pids+=("$!")
done
for pid in "${pids[@]}";do wait "$pid";done
python3 tests/audit.py "$cache" authentic/in authentic/rows import/publication/results/authentic authentic/audit
