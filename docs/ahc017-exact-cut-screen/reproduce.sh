#!/usr/bin/env bash
set -euo pipefail
h="$(cd "$(dirname "$0")" && pwd)"
w="$(realpath -m "${1:?new work dir required}")"; mode="${2:-fixed}"; cpus="${3:-$(python3 -c 'import os; print(min(os.sched_getaffinity(0)))')}"
cpu="${cpus%%,*}"
test ! -e "$w"
mkdir -p "$w/official"; cd "$w/official"
curl -fsSL https://img.atcoder.jp/ahc017/a7a9e57e.zip -o tools.zip
curl -fsSL https://img.atcoder.jp/ahc017/seeds.txt -o seeds
echo 'a143383aef48481af19fe83d8bb2397feb641ca17bc6d5cb685ce085938c8ab7  tools.zip' | sha256sum -c -
echo '0522b6c3da4e413908209488368988ebce3b3809c0d9278dc9adaf804896fa23  seeds' | sha256sum -c -
unzip -q tools.zip
cargo build --manifest-path tools/Cargo.toml --locked --release --bin gen --bin vis
t="$w/official/tools/target/release"; o="$w/official"
cd "$w"
g++ -std=c++23 -O3 "$h/score_fast.cpp" -o "$w/independent"
g++ -std=c++23 "$h/frozen.cpp" -o "$w/frozen"
g++ -std=c++23 "$h/challenger.cpp" -o "$w/challenger"
if [[ "$mode" == fixed ]]; then
 python3 -B "$h/fixed_ref.py" "$w/ref.cpp"
 g++ -std=c++23 -DAHC017_DIAG=1 -DAHC017_FIXED_PROPOSALS=36000 "$w/ref.cpp" -o "$w/ref"
 for n in 0 1 2 3; do
  g++ -std=c++23 -DAHC017_DIAG=1 -DAHC017_FIXED_PROPOSALS=36000 -DAHC017_SCREEN="$n" "$h/candidate.cpp" -o "$w/v$n"
 done
 g++ -std=c++23 -DAHC017_DIAG=1 -DAHC017_FIXED_PROPOSALS=36000 -DAHC017_ELIGIBILITY_PLAN=1 "$h/candidate.cpp" -o "$w/mask"
 g++ -std=c++23 -DAHC017_DIAG=1 -DAHC017_FIXED_PROPOSALS=36000 -DAHC017_USE_FLOOR=1 -DAHC017_FLOOR_ORDER=0 "$h/candidate.cpp" -o "$w/floor"
 taskset -c "$cpu" python3 -B "$h/bench.py" "$t/gen" "$t/vis" "$w/independent" "$o/seeds" "$h/excluded-study-seeds.txt" "$w/fixed" "$w/fixed.csv" fixed 12 \
   "old=$w/ref" "plain=$w/v0" "cheap=$w/v1" "cut=$w/v2" "histcut=$w/v3" "mask=$w/mask" "cache=$w/floor" --mode fixed
 cmp "$h/fixed.manifest.json" "$w/fixed/manifest.json"
 g++ -std=c++23 -DAHC017_DIAG=1 -DAHC017_FIXED_PROPOSALS=6000 "$w/ref.cpp" -o "$w/ref6"
 g++ -std=c++23 -DAHC017_DIAG=1 -DAHC017_FIXED_PROPOSALS=6000 -DAHC017_SCREEN=3 -DAHC017_VERIFY_PRUNE=1 "$h/candidate.cpp" -o "$w/prove"
 taskset -c "$cpu" python3 -B "$h/bench.py" "$t/gen" "$t/vis" "$w/independent" "$o/seeds" "$h/excluded-study-seeds.txt" "$w/replay" "$w/replay.csv" fixed 6 \
   "old=$w/ref6" "prove=$w/prove" --mode replay
 g++ -std=c++23 "$h/library-proposal/test_partial_lower_bound.cpp" -o "$w/test-lib"; "$w/test-lib"
elif [[ "$mode" == held ]]; then
 g++ -std=c++23 -DAHC017_USE_FLOOR=1 -DAHC017_FLOOR_ORDER=0 "$h/candidate.cpp" -o "$w/faster"
 arms=("old=$w/frozen" "selected=$w/challenger")
 if grep -q '"selected": "joint"' "$h/freeze-choice.json";then arms+=("faster=$w/faster");fi
 for phase in holdout stress; do
  taskset -c "$cpu" python3 -B "$h/bench.py" "$t/gen" "$t/vis" "$w/independent" "$o/seeds" "$h/excluded-study-seeds.txt" "$w/$phase" "$w/$phase.csv" "$phase" 12 "${arms[@]}" --mode score
  cmp "$h/$phase.manifest.json" "$w/$phase/manifest.json"
 done
elif [[ "$mode" == formal ]]; then
 curl -fsSL https://atcoder.jp/contests/ahc017/results/json -o "$o/ranks"
 curl -fsSL https://huggingface.co/datasets/SakanaAI/ALE-Bench/resolve/main/ahc017.zip -o "$o/archive.zip"
 "$t/gen" "$o/seeds" -d "$w/original"
 python3 -B "$h/audit_preflight.py" "$o" "$w/original" "$w/proof"
 cmp "$w/proof/identity.json" "$h/official-identity.json"
 for arm in frozen challenger; do
   python3 -B "$h/solve_batch.py" "$w/$arm" "$w/original" "$w/solutions-$arm" --cpu "$cpus"
   python3 -B "$h/audit_cases.py" "$t/vis" "$w/independent" "$w/original" "$w/solutions-$arm" "$w/scored-$arm" --cpu "$cpus"
 done
 python3 -B "$h/combine.py" "$o" "$w/original" "$w/formal" "frozen=$w/scored-frozen" "challenger=$w/scored-challenger"
else
 echo 'mode should be fixed, held, or formal' >&2; exit 2
fi
