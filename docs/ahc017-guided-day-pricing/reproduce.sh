#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "${1:?new directory required}")"
mode="${2:-held}"
cpus="${3:-$(python3 -c 'import os;print(min(os.sched_getaffinity(0)))')}"
cpu="${cpus%%,*}"
test ! -e "$work"
mkdir -p "$work/official"
cd "$work/official"
curl -fsSL https://img.atcoder.jp/ahc017/a7a9e57e.zip -o tools.zip
curl -fsSL https://img.atcoder.jp/ahc017/seeds.txt -o seeds
echo 'a143383aef48481af19fe83d8bb2397feb641ca17bc6d5cb685ce085938c8ab7  tools.zip' | sha256sum -c -
echo '0522b6c3da4e413908209488368988ebce3b3809c0d9278dc9adaf804896fa23  seeds' | sha256sum -c -
unzip -q tools.zip
cargo build --manifest-path tools/Cargo.toml --locked --release --bin gen --bin vis
tool="$work/official/tools/target/release"
cd "$work"
# The checker is not the solver; optimized build only to expedite reproduction.
g++ -std=c++23 -O3 "$here/score_fast.cpp" -o "$work/independent"
for arm in incumbent final_solver; do
  g++ -std=c++23 "$here/$arm.cpp" -o "$work/$arm"
done
g++ -std=c++23 -DAHC017_TOTAL_MS=3700 -DAHC017_DIAG=1 "$here/incumbent.cpp" -o "$work/control"
if [[ "$mode" == held ]]; then
  for phase in holdout stress; do
    taskset -c "$cpu" python3 -B "$here/study.py" "$tool/gen" "$tool/vis" "$work/independent" "$work/official/seeds" "$work/$phase" "$work/$phase.csv" "$phase" \
      "control=$work/control" "frozen=$work/final_solver"
    cmp "$here/$phase.manifest.json" "$work/$phase/manifest.json"
  done
elif [[ "$mode" == units ]]; then
  for script in check_kernel test_ledger; do
    g++ -std=c++23 "$here/$script.cpp" -o "$work/$script"
  done
  taskset -c "$cpu" "$work/check_kernel"
  taskset -c "$cpu" python3 -B "$here/study.py" "$tool/gen" "$tool/vis" "$work/independent" "$work/official/seeds" "$work/dev" "$work/dev.csv" dev \
      "control=$work/control" --cap 6
  taskset -c "$cpu" "$work/test_ledger" "$work"/dev/in/{0000,0001,0002,0003,0004,0005}.txt
  g++ -std=c++23 "$here/library-proposal/test_distance_ledger.cpp" -o "$work/test_distance_ledger"
  "$work/test_distance_ledger"
elif [[ "$mode" == formal ]]; then
  curl -fsSL https://atcoder.jp/contests/ahc017/results/json -o "$work/official/ranks"
  curl -fsSL https://huggingface.co/datasets/SakanaAI/ALE-Bench/resolve/main/ahc017.zip -o "$work/official/archive.zip"
  "$tool/gen" "$work/official/seeds" -d "$work/original"
  python3 -B "$here/audit_preflight.py" "$work/official" "$work/original" "$work/preflight"
  cmp "$work/preflight/identity.json" "$here/official-identity.json"
  for arm in incumbent final_solver; do
   python3 -B "$here/solve_batch.py" "$work/$arm" "$work/original" "$work/solutions-$arm" --cpu "$cpus"
   python3 -B "$here/audit_cases.py" "$tool/vis" "$work/independent" "$work/original" "$work/solutions-$arm" "$work/scored-$arm" --cpu "$cpus"
  done
  python3 -B "$here/combine.py" "$work/official" "$work/original" "$work/formal" "incumbent=$work/scored-incumbent" "frozen=$work/scored-final_solver"
else
  echo 'mode must be held, units, or formal' >&2; exit 2
fi
