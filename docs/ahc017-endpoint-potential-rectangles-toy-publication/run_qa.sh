#!/usr/bin/env bash
set -euo pipefail
src=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
if [[ $# != 3 || "$3" != /* ]]; then echo 'usage: run_qa.sh lock cpu /absolute/new-run' >&2;exit 2; fi
lock=$1;cpu=$2;out=$3
if [[ ! -f "$lock" || -e "$out" ]]; then echo 'missing lock or existing output' >&2;exit 3;fi
cd "$src"
sha256sum -c SOURCE_SHA256SUMS
exec 9<"$lock"
if ! flock -nx 9; then echo 'shared lock busy, no compile/QA performed' >&2;exit 75;fi
printf 'lock acquired %s JST\n' "$(TZ=Asia/Tokyo date '+%F %T.%3N')"
unl() { flock -u 9; printf 'lock released %s JST\n' "$(TZ=Asia/Tokyo date '+%F %T.%3N')"; }
trap unl EXIT
mkdir -- "$out"
stat -Lc '%d:%i' "$lock" > "$out/lock-id.txt"
taskset -c "$cpu" sh -c 'taskset -pc $$' > "$out/affinity.txt"
taskset -c "$cpu" g++ --version > "$out/compiler.txt"
taskset -c "$cpu" timeout --kill-after=2s 20s python3 -B oracle.py --fixtures "$out/fixtures.txt"
taskset -c "$cpu" timeout --kill-after=2s 70s g++ -std=gnu++23 -Wall -Wextra -Wconversion -Werror potential_rect.cpp -o "$out/probe" \
  > "$out/compile.stdout" 2> "$out/compile.stderr"
taskset -c "$cpu" timeout --kill-after=2s 30s "$out/probe" < "$out/fixtures.txt" > "$out/results.tsv" 2> "$out/probe.stderr"
taskset -c "$cpu" timeout --kill-after=2s 45s python3 -B oracle.py --check "$out/results.tsv" > "$out/summary.json" 2> "$out/verify.stderr"
(cd "$out" && sha256sum compiler.txt fixtures.txt compile.stdout compile.stderr results.tsv probe.stderr summary.json verify.stderr > RAW_SHA256SUMS)
