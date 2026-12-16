#!/usr/bin/env bash
set -euo pipefail
h="$(cd "$(dirname "$0")" && pwd)"
w="$(realpath -m "${1:?new work directory}")"
mode="${2:-kernel}"
raw="${3:-2}"; one="${raw%%,*}"; judges="${4:-$raw}"
test ! -e "$w"; mkdir -p "$w"
g++ -std=gnu++23 "$h/test_compound.cpp" -o "$w/test-transactions"
"$w/test-transactions"
g++ -std=gnu++23 "$h/test_ghost.cpp" -o "$w/test-ghost"
"$w/test-ghost"
g++ -std=gnu++23 "$h/library-proposal/test_planar_dual_faces.cpp" -o "$w/test-library"
"$w/test-library"
if [[ "$mode" == kernel ]]; then exit; fi
mkdir "$w/official"
if [[ -n "${OFFICIAL_CACHE:-}" ]];then
 cp "$OFFICIAL_CACHE"/{tools.zip,seeds} "$w/official"
else
 curl -fsSL 'https://img.atcoder.jp/ahc017/a7a9e57e.zip' -o "$w/official/tools.zip"
 curl -fsSL 'https://img.atcoder.jp/ahc017/seeds.txt' -o "$w/official/seeds"
fi
(
 cd "$w/official"
 echo 'a143383aef48481af19fe83d8bb2397feb641ca17bc6d5cb685ce085938c8ab7  tools.zip' | sha256sum -c -
 echo '0522b6c3da4e413908209488368988ebce3b3809c0d9278dc9adaf804896fa23  seeds' | sha256sum -c -
 unzip -q tools.zip
 if [[ -n "${OFFICIAL_BIN_DIR:-}" ]]; then
  mkdir -p tools/target/release
  cp "$OFFICIAL_BIN_DIR"/{gen,vis} tools/target/release/
  (cd tools/target/release; sha256sum -c "$h/official-local-binaries.sha256")
 else
  cargo build --manifest-path tools/Cargo.toml --release --locked --bin gen --bin vis
 fi
)
t="$w/official/tools/target/release"; orig="$w/official/seeds"
g++ -std=gnu++23 "$h/score_fast.cpp" -o "$w/independent"
g++ -std=gnu++23 "$h/frozen.cpp" -o "$w/old"
g++ -std=gnu++23 "$h/cache_only.cpp" -o "$w/cache"
if [[ "$mode" == blind ]]; then
 for arm in A0 B0 A1 B1;do
  g++ -std=gnu++23 -DAHC017_DIAG "$h/arm-${arm}.cpp" -o "$w/$arm"
 done
 g++ -std=gnu++23 -DAHC017_DIAG -DAHC017_TOTAL_MS=4450 "$h/frozen.cpp" -o "$w/extra"
 (
 cd "$w"
 bash "$h/bench_phase.sh" "$w" "$t" "$orig" "$one" dev dev-round0 old=old cache=cache extra=extra A0=A0 B0=B0
 bash "$h/bench_phase.sh" "$w" "$t" "$orig" "$one" devwide dev-round1 old=old cache=cache A0=A0 A1=A1 B0=B0 B1=B1
 )
elif [[ "$mode" == fixed ]]; then
 python3 -B "$h/fixed_ref.py" "$w/frozen-fixed.cpp"
 g++ -std=gnu++23 -DAHC017_FIXED_PROPOSALS=16000 -DAHC017_DIAG "$w/frozen-fixed.cpp" -o "$w/old-fixed"
 for key in cache_only dual-only speed-only;do
  g++ -std=gnu++23 -DAHC017_FIXED_PROPOSALS=16000 -DAHC017_DIAG "$h/$key.cpp" -o "$w/$key-fixed"
 done
 (
 cd "$w"
 bash "$h/bench_phase.sh" "$w" "$t" "$orig" "$one" fixed fixed-roll old=old-fixed cache=cache_only-fixed --mode fixed --repeat 2
 bash "$h/bench_phase.sh" "$w" "$t" "$orig" "$one" fixed fixed-new-speed old=cache_only-fixed skip=speed-only-fixed dual=dual-only-fixed --mode fixed --repeat 2
 )
elif [[ "$mode" == holdout ]];then
 : "${CANDIDATE_SOURCE:?Set CANDIDATE_SOURCE to the chosen frozen .cpp file; see README.}"
 g++ -std=gnu++23 "$CANDIDATE_SOURCE" -o "$w/challenger"
 arms=("old=$w/old" "cache=$w/cache")
 if [[ "${ALL_MATCHED:-0}" == 1 ]];then
  g++ -std=gnu++23 -DAHC017_TOTAL_MS=4450 -DAHC017_DIAG "$h/frozen.cpp" -o "$w/extra"
  g++ -std=gnu++23 "$h/arm-B0.cpp" -o "$w/B0"
  arms+=("extra=$w/extra" "B0=$w/B0")
 fi
 arms+=("challenger=$w/challenger")
 for item in holdout:36 stress:18;do
  phase="${item%:*}"; count="${item#*:}"
  python3 -B "$h/bench_split.py" "$t/gen" "$t/vis" "$w/independent" "$orig" "$h/excluded-prior.txt" "$w/$phase" \
   "$w/$phase.csv" "$phase" "$count" "${arms[@]}" --core "$one" --scorers "$judges"
  cmp "$w/$phase/manifest.json" "$h/$phase.manifest.json"
 done
 python3 -B "$h/gate.py" "$w/holdout.csv" "$w/stress.csv" --outfile "$w/gate.json"
 if [[ "${ALL_MATCHED:-0}" == 1 ]];then
  python3 -B "$h/gate.py" "$w/holdout.csv" "$w/stress.csv" --candidate B0 --outfile "$w/gate_B0.json"
 fi
elif [[ "$mode" == formal ]];then
 : "${CANDIDATE_SOURCE:?Frozen standalone candidate required}"
 : "${PASSED_GATE:?Heldout gate JSON from the same frozen source is required}"
 python3 - "$PASSED_GATE" <<'PY'
import json,sys
assert json.load(open(sys.argv[1]))['passed']
PY
 printf 'Frozen source before formal scoring:\n'
 sha256sum "$CANDIDATE_SOURCE"
 g++ -std=gnu++23 "$CANDIDATE_SOURCE" -o "$w/challenger"
 if [[ -n "${OFFICIAL_CACHE:-}" ]];then
  cp "$OFFICIAL_CACHE"/{archive.zip,ranks} "$w/official"
 else
  curl -fsSL 'https://huggingface.co/datasets/SakanaAI/ALE-Bench/resolve/main/ahc017.zip' -o "$w/official/archive.zip"
  curl -fsSL 'https://atcoder.jp/contests/ahc017/results/json' -o "$w/official/ranks"
 fi
 "$t/gen" "$orig" -d "$w/original"
 python3 -B "$h/audit_preflight.py" "$w/official" "$w/original" "$w/preflight"
 cmp "$w/preflight/identity.json" "$h/official-identity.json"
 python3 -B "$h/formal_pipeline.py" "$w/challenger" "$t/vis" "$w/independent" "$w/original" "$w/solutions-new" "$w/scored-new" --cpu "$raw"
 python3 -B "$h/combine.py" "$w/official" "$w/original" "$w/formal" "new=$w/scored-new"
else
 echo "kernel, blind, fixed, holdout or formal" >&2; exit 2
fi
