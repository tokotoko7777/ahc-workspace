#!/usr/bin/env bash
set -euo pipefail
[[ $# == 1 && "$1" =~ ^[0-9a-f]{64}$ ]] || exit 2
sha="$1"
stage=$(cd -- "$(dirname -- "$0")/.." && pwd -P)
[[ "$(sha256sum "$stage/SHA256SUMS" | cut -d' ' -f1)" == "$sha" ]] || exit 2
(cd -- "$stage" && sha256sum --strict -c SHA256SUMS && cd protocol && sha256sum --strict -c ../REGISTERED_PROTOCOL.sha256)
base=$(cd -- "$stage/../../.." && pwd -P)
out="$base/once-artificial"
[[ ! -e "$out" && ! -L "$out" ]] || { echo "frozen synthetic attempt exists" >&2; exit 75; }
exec 9</workspace/shared/ahc-matched-benchmark.lock
flock -x -n -E 77 9
mkdir -m 700 -- "$out"
utc(){ date -u '+%Y-%m-%dT%H:%M:%S.%NZ'; }
cleanup(){
    status="$?"
    trap - EXIT
    set +e
    flock -u 9
    unlocked="$?"
    exec 9<&-
    printf 'release_utc=%s status=%s unlock=%s\n' "$(utc)" "$status" "$unlocked" >> "$out/lock.log"
    if [[ "$unlocked" != 0 && "$status" == 0 ]]; then exit 4; fi
    exit "$status"
}
trap cleanup EXIT
printf 'acquired_utc=%s cpu=8 stage=%s\n' "$(utc)" "$sha" > "$out/lock.log"
(
 ulimit -t 18
 ulimit -v 524288
 env -u PYTHONPATH PYTHONNOUSERSITE=1 PYTHONHASHSEED=0 \
 taskset -c 8 timeout -s TERM -k 2s 25s python3 -B "$stage/src/audit.py" --out "$out"
) > "$out/stdout.log" 2> "$out/stderr.log"
