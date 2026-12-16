#!/usr/bin/env bash
# Run from any shell directory. WSL/Linux recommended for CPU pinning.
set -euo pipefail
p="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "$1")"
mode="$(if [[ "$#" -ge 2 ]]; then printf %s "$2"; else printf %s held; fi)"
solver_core="$(if [[ "$#" -ge 3 ]]; then printf %s "$3"; else python3 -c 'import os;print(min(os.sched_getaffinity(0)))'; fi)"
score_cores="$(if [[ "$#" -ge 4 ]]; then printf %s "$4"; else printf %s "$solver_core"; fi)"
mkdir -p "$work/official" "$work/bin" "$work/samples"
official="$work/official"
fetch() {
  local url="$1" output="$2" digest="$3"
  test -s "$output" || curl -fsSL --connect-timeout 12 --max-time 90 "$url" -o "$output"
  printf '%s  %s\n' "$digest" "$output"|sha256sum -c -
}
if [[ "$mode" == compile || "$mode" == held ]]; then
  g++ -std=gnu++23 "$p/final-narrow.cpp" -o "$work/bin/narrow"
  g++ -std=gnu++23 "$p/final-wide.cpp" -o "$work/bin/wide"
  g++ -std=gnu++23 "$p/frozen.cpp" -o "$work/bin/official-previous"
  g++ -std=gnu++23 "$p/stronger-old.cpp" -o "$work/bin/official-previous-extra"
  g++ -std=gnu++23 "$p/score_fast.cpp" -o "$work/bin/independent"
fi
if [[ "$mode" == units ]]; then
  for script in test_destination_bound test_sparse_parent test_monotone_batch; do
    g++ -std=gnu++23 "$p/$script.cpp" -o "$work/bin/$script"
    taskset -c "$solver_core" "$work/bin/$script"
  done
  for script in test_distinct_small_assignment test_tiny_partition_plan; do
    g++ -std=gnu++23 "$p/library-proposal/$script.cpp" -o "$work/bin/$script"
    taskset -c "$solver_core" "$work/bin/$script"
  done
  exit
fi
if [[ "$mode" == compile ]];then exit;fi
if [[ "$mode" != held ]];then echo 'mode: compile, units, held' >&2;exit 2;fi
fetch https://img.atcoder.jp/ahc017/a7a9e57e.zip "$official/tools.zip" a143383aef48481af19fe83d8bb2397feb641ca17bc6d5cb685ce085938c8ab7
fetch https://img.atcoder.jp/ahc017/seeds.txt "$official/seeds" 0522b6c3da4e413908209488368988ebce3b3809c0d9278dc9adaf804896fa23
if [[ ! -d "$official/tools" ]]; then (cd "$official";unzip -q tools.zip);fi
cargo build --manifest-path "$official/tools/Cargo.toml" --locked --release --bin gen --bin vis
v="$official/tools/target/release"
run() {
  local tag="$1" size="$2" arm="$3"
  shift 3
  python3 -B "$p/bench_resume.py" "$v/gen" "$v/vis" "$work/bin/independent" "$official/seeds" "$p/excluded-prior.txt" "$work/samples/$tag" \
    "$work/$tag.csv" "$tag" "$size" "old=$work/bin/official-previous" "strong=$work/bin/official-previous-extra" "$@" \
    "candidate=$work/bin/$arm" --core "$solver_core" --scorers "$score_cores"
}
run holdout 36 narrow
run stress 24 narrow
run confirm 36 wide "narrow=$work/bin/narrow"
run stresswide 24 wide
