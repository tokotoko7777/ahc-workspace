#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "${1:?fresh working directory required}")"
mode="${2:-held}"; cpus="${3:-}"
if [[ -e "$work" ]]; then echo "Use a new directory." >&2; exit 2; fi
mkdir -p "$work/official" "$work/original"
pin=(); [[ -z "$cpus" ]] || pin=(taskset -c "${cpus%% *}")
curl -fSsL https://img.atcoder.jp/ahc031/PJcas1sL.zip -o "$work/official/tools.zip"
curl -fSsL https://img.atcoder.jp/ahc031/seeds.txt -o "$work/official/seeds"
(
 cd "$work/official"
 sha256sum -c <<'S'
20ca7cfc237ddd37a2ec5cffcaa126b3b47fa1e1d2bd99cfe15066e05e3315fc  tools.zip
16f021f46aad43a81ad05ebf38ed2b6ac813eafacbb6ad98549832218314db8f  seeds
S
 unzip -q tools.zip
)
tools="$work/official/tools"
cargo build --locked --release --manifest-path "$tools/Cargo.toml" --bin gen --bin vis
for x in candidate incumbent test_spine test_templates; do
  g++ -std=c++23 "$here/$x.cpp" -o "$work/$x"
done
"${pin[@]}" "$work/test_spine"
"${pin[@]}" "$work/test_templates"
if [[ "$mode" == held ]]; then
  ex=()
  for split in dev pilot held-a held-b stress; do
    python3 -B "$here/generate.py" "$tools" "$work/official/seeds" "$work/$split" "$split" "${ex[@]}"
    diff -u "$here/$split-seeds.csv" "$work/$split/meta.csv"
    ex+=(--exclude "$work/$split/meta.csv")
    case "$split" in
      held-a|held-b|stress)
        "${pin[@]}" python3 -B "$here/measure.py" "$tools" "$work/$split/in" "$work/$split/meta.csv" "$work/$split.csv" \
          incumbent="$work/incumbent" candidate="$work/candidate";;
    esac
  done
elif [[ "$mode" == formal ]]; then
  curl -fSsL https://img.atcoder.jp/ahc_standings/ahc031/input.csv -o "$work/official/inputs"
  curl -fSsL https://img.atcoder.jp/ahc_standings/ahc031/result.csv -o "$work/official/scores"
  curl -fSsL https://atcoder.jp/contests/ahc031/results/json -o "$work/official/ranks"
  (cd "$work/original"; "$tools/target/release/gen" "$work/official/seeds" --verbose > generated.csv)
  diff -u <(tr -d '\r' < "$work/official/inputs") <(tr -d '\r' < "$work/original/generated.csv")
  if [[ -z "$cpus" ]]; then cpus="$(python3 -c 'import os; print(min(os.sched_getaffinity(0)))')"; fi
  for x in incumbent candidate; do
    bash "$here/worker.sh" "$tools" "$work/original/in" "$work/official/inputs" "$work/$x-rows" "$cpus" "$x=$work/$x"
  done
  python3 -B "$here/audit.py" "$work/official" "$work/original/in" "$work/incumbent-rows" "$work/audit" --new "$work/candidate-rows"
else
  echo "Unknown mode: $mode (held or formal)" >&2; exit 2
fi
