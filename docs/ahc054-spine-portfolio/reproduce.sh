#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
work="$(realpath -m "${1:?new work directory required}")"
mode="${2:-held}"
cpus="${3:-$(python3 -c 'import os; print(min(os.sched_getaffinity(0)))')}"
cpu="${cpus%%,*}"
test ! -e "$work"
mkdir -p "$work/archive"
cd "$work/archive"
curl --fail --silent --show-error --location https://img.atcoder.jp/ahc054/YDAxDRZr_v2.zip -o tools.zip
echo '1410408e787880e574e7b0a709798c9682e45be7358da2c134ea386b4d7c33e3  tools.zip' | sha256sum -c -
unzip -q tools.zip
curl --fail --silent --show-error --location https://img.atcoder.jp/ahc054/seeds.txt -o official-seeds.txt
echo 'f46e04db0ec8f80d641bbc8e166b1d2f4050a340b356acea1adce1a41a0a7fc8  official-seeds.txt' | sha256sum -c -
cargo build --manifest-path tools/Cargo.toml --locked --release --bin gen --bin tester
archive="$work/archive"; tool="$archive/tools/target/release"
cd "$work"
for p in final_solver incumbent prior replay; do
  g++ -std=c++23 "$here/$p.cpp" -o "$work/$p"
done
g++ -std=c++23 -DAHC054_TRACE=1 -DAHC054_MULTI=0 "$here/final_solver.cpp" -o "$work/matched"
{ printf '%s\n' '#define AHC054_TRACE 1' '#define AHC054_MULTI 0' '#define AHC054_WORK 44' '#define AHC054_PLAN_MS 1100'; cat "$here/final_solver.cpp"; } > "$work/control.cpp"
g++ -std=c++23 "$work/control.cpp" -o "$work/control"
if [[ "$mode" == formal ]]; then
  curl --fail --silent --show-error --location https://img.atcoder.jp/ahc_standings/ahc054/input.csv -o "$archive/official-inputs.csv"
  curl --fail --silent --show-error --location https://img.atcoder.jp/ahc_standings/ahc054/result.csv -o "$archive/official-scores.csv"
  curl --fail --silent --show-error --location https://atcoder.jp/contests/ahc054/results/json -o "$archive/official-ranks.json"
  "$tool/gen" "$archive/official-seeds.txt" -d "$work/original"
  for p in incumbent prior final_solver control; do
    mkdir -p "$work/formal-$p"; ln -s "$work/original" "$work/formal-$p/inputs"
    src="$here/$p.cpp"; [[ "$p" != control ]] || src="$work/control.cpp"
    python3 -B "$here/audit.py" "$tool/gen" "$tool/tester" "$work/replay" "$archive"/official-{seeds.txt,inputs.csv,scores.csv,ranks.json} "$work/formal-$p" \
      --binary "$work/$p" --source "$src" --cores "$cpus"
  done
  python3 -B "$here/joint_rank.py" "$archive" "$work/original" "$work/joint" "old=$work/formal-prior" "incumbent=$work/formal-incumbent" \
      "single=$work/formal-control" "frozen=$work/formal-final_solver"
elif [[ "$mode" == held ]]; then
  for phase in held stress; do
    taskset -c "$cpu" python3 -B "$here/study.py" "$tool/gen" "$tool/tester" "$work/replay" "$archive/official-seeds.txt" "$work/$phase.csv" "$phase" \
        "old=$work/incumbent" "matched=$work/matched" "control=$work/control" "frozen=$work/final_solver" --work "$work"
    diff -u "$here/$phase.manifest.csv" "$work/$phase.manifest.csv"
  done
elif [[ "$mode" == units ]]; then
  g++ -std=c++23 "$here/check_structure.cpp" -o "$work/check"
  g++ -std=c++23 "$here/bench_capture.cpp" -o "$work/bench_capture"
  g++ -std=c++23 -DAHC054_TRACE=1 -DAHC054_VARIANT=1 "$here/geometry.cpp" -o "$work/near"
  taskset -c "$cpu" python3 -B "$here/study.py" "$tool/gen" "$tool/tester" "$work/replay" "$archive/official-seeds.txt" "$work/dev.csv" dev "near=$work/near" --work "$work"
  diff -u "$here/dev.manifest.csv" "$work/dev.manifest.csv"
  taskset -c "$cpu" "$work/check" "$work"/dev/in/*.txt
  taskset -c "$cpu" "$work/bench_capture" "$work"/dev/in/*.txt
  python3 -B "$here/make_visibility.py" "$work/visibility_core.cpp"
  g++ -std=c++23 -I "$work" "$here/bench_visibility.cpp" -o "$work/bench_visibility"
  taskset -c "$cpu" "$work/bench_visibility" "$work"/dev/in/*.txt
else
  echo 'mode must be formal, held or units' >&2; exit 2
fi
