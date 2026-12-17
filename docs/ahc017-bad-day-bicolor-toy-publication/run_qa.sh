#!/usr/bin/env bash
set -euo pipefail
src=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
if [[ $# != 3 || "$3" != /* ]]; then echo "usage: run_qa.sh lock cpu /absolute/new-run" >&2; exit 2; fi
lock=$1; cpu=$2; target=$3
if [[ ! -f "$lock" || -e "$target" ]]; then echo 'lock missing or output already exists' >&2; exit 3; fi
cd "$src"
sha256sum -c SOURCE_SHA256SUMS
exec 9<"$lock"
if ! flock -nx 9; then echo 'shared lock busy; no compile or QA started' >&2; exit 75; fi
printf 'lock acquired %s JST\n' "$(TZ=Asia/Tokyo date '+%F %T.%3N')"
done_lock() { flock -u 9; printf 'lock released %s JST\n' "$(TZ=Asia/Tokyo date '+%F %T.%3N')" ; }
trap done_lock EXIT
mkdir -- "$target"
stat -Lc '%d:%i' "$lock" > "$target/lock-id.txt"
taskset -c "$cpu" sh -c 'taskset -pc $$' > "$target/affinity.txt"
taskset -c "$cpu" g++ --version > "$target/compiler.txt"
taskset -c "$cpu" timeout --kill-after=2s 12s python3 -B verify.py --write-fixtures "$target/fixtures.txt"
taskset -c "$cpu" timeout --kill-after=2s 75s g++ -std=gnu++23 -Wall -Wextra -Wconversion -Werror bicolor.cpp -o "$target/bicolor" \
  > "$target/compile.stdout" 2> "$target/compile.stderr"
taskset -c "$cpu" timeout --kill-after=2s 35s "$target/bicolor" < "$target/fixtures.txt" \
  > "$target/results.tsv" 2> "$target/solver.stderr"
taskset -c "$cpu" timeout --kill-after=2s 100s python3 -B verify.py --verify "$target/results.tsv" \
  > "$target/summary.json" 2> "$target/verify.stderr"
(cd "$target" && sha256sum ./affinity.txt ./compiler.txt ./compile.stdout ./compile.stderr ./fixtures.txt \
  ./results.tsv ./solver.stderr ./summary.json ./verify.stderr > RAW_SHA256SUMS)
