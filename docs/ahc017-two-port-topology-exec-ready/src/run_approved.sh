#!/usr/bin/env bash
set -euo pipefail
test "$#" -eq 2 || { echo "Usage: $0 WORKSPACE FROZEN_SHA256SUMS_SHA" >&2; exit 2; }
workspace=$(cd -- "$1" && pwd -P)
stage=$(cd -- "$(dirname -- "$0")/.." && pwd -P)
expected="$2"
[[ "$expected" =~ ^[0-9a-f]{64}$ ]] || exit 2
[[ "$stage" == "$workspace/"* ]] || exit 2
[[ "$(sha256sum "$stage/SHA256SUMS" | cut -d' ' -f1)" == "$expected" ]] || exit 2
(cd -- "$stage" && sha256sum --strict -c SHA256SUMS)
base="$workspace/ahc017_two_port_topology_exec_20261217"
out="$base/sealed-run-once"
test -d "$base"
[[ ! -e "$out" && ! -L "$out" ]] || { echo "One-shot start already recorded" >&2; exit 75; }
lock=/workspace/shared/ahc-matched-benchmark.lock
test -f "$lock"
exec 9<"$lock"
flock -x -n -E 77 9
mkdir -m 700 -- "$out"
utc(){ date -u '+%Y-%m-%dT%H:%M:%S.%NZ'; }
on_exit(){
    code="$?"
    trap - EXIT
    set +e
    flock -u 9
    local unlock="$?"
    exec 9<&-
    printf 'release_utc=%s exit=%s unlock=%s\n' "$(utc)" "$code" "$unlock" >> "$out/lock.log"
    if [[ "$unlock" != 0 && "$code" == 0 ]]; then exit 4; fi
    exit "$code"
}
trap on_exit EXIT
printf 'acquired_utc=%s requested_cpu=8 stage=%s\n' "$(utc)" "$expected" > "$out/lock.log"
(
    ulimit -t 15
    ulimit -v 524288
    env -u PYTHONPATH PYTHONNOUSERSITE=1 PYTHONHASHSEED=0 \
        taskset -c 8 timeout -s TERM -k 2s 35s python3 -B "$stage/src/measure.py" \
          --workspace "$workspace" --one-shot-out "$out" --stage-sha256 "$expected"
) > "$out/run.stdout" 2> "$out/run.stderr"
