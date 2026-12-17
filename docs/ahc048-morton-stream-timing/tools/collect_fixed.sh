#!/usr/bin/env bash
# Reproduce in a new local work directory, not as a continuation of the publication.
set -euo pipefail
if [[ $# -ne 4 ]]; then printf 'usage: %s exact|build|query workdir cpu shared-lock-file\n' "$0" >&2; exit 2; fi
phase=$1
work=$(realpath -e "$2")
cpu=$3
lock=$(realpath -e "$4")
tools=$(cd "$(dirname "$0")" && pwd)
base=$(dirname "$tools")
[[ $cpu =~ ^[0-9]+$ && -f "$lock" && -x "$work/feed_perf" ]]
[[ $work != "$base" ]]
case "$phase" in
  exact) cap=120; expected=6 ;;
  build) cap=180; expected=96 ;;
  query) cap=270; expected=96 ;;
  *) exit 2 ;;
esac
out="$work/$phase"
[[ ! -e "$out" ]]
cmp "$base/evidence/tape-manifest.json" "$work/tapes/manifest.json"
python3 -B "$tools/verify_tapes.py" "$work/tapes" >/dev/null
if [[ $phase != exact ]]; then
  python3 -B "$tools/collection_commands.py" exact --check "$work/exact" --work "$work"
fi
if [[ $phase == query ]]; then
  python3 -B "$tools/collection_commands.py" build --check "$work/build" --work "$work"
fi
exec 9<>"$lock"
flock -nx 9 || { echo busy >&2; exit 88; }
mkdir "$out"
python3 -B "$tools/collection_commands.py" "$phase" > "$out/commands.tsv"
[[ $(wc -l < "$out/commands.tsv") = "$expected" ]]
sha256sum "$work/feed_perf" | cut -d' ' -f1 > "$out/binary.sha256"
taskset -pc "$cpu" "$$" > "$out/affinity.stdout"
stamp() { date -u +%Y-%m-%dT%H:%M:%S.%NZ; }
stamp > "$out/utc-acquired.txt"
run_status=0
timeout --signal=TERM -k 4s "$cap" bash -c '
  set -euo pipefail
  export LC_ALL=C LANG=C TZ=UTC
  cd "$1"
  out=$2
  bad=0
  while IFS=$'"'"'\t'"'"' read -r -a argv; do
    name=$(printf "%03d" "${argv[0]}")
    code=0
    timeout --signal=TERM --foreground -k 2s 45s ./feed_perf "${argv[@]:1}" \
      >"$out/$name.stdout" 2>"$out/$name.stderr" || code=$?
    printf "%s\n" "$code" > "$out/$name.exit"
    if [[ $code -ne 0 || -s "$out/$name.stderr" ]]; then bad=1; fi
  done < "$out/commands.tsv"
  exit "$bad"
' bash "$work" "$out" || run_status=$?
printf '%s\n' "$run_status" > "$out/window.exit"
flock -u 9
stamp > "$out/utc-released.txt"
if [[ $run_status != 0 ]]; then echo "unjudged: keep raw, do not fill or rerun" >&2; exit "$run_status"; fi
python3 -B "$tools/collection_commands.py" "$phase" --check "$out" --work "$work"
