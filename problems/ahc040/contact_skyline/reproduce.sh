#!/usr/bin/env bash
# GNU C++23, Python 3 (no package), Cargo, curl, unzip, taskset (when pinned).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")" && pwd)
work=${1:?Provide a fresh working directory outside this publication folder.}
cpu=${2:-none}
mkdir -p "$work"
cd "$work"
work="$PWD"
mkdir -p run
if [[ ! -f tools.zip ]]; then curl -fL --retry 2 https://img.atcoder.jp/ahc040/RGoXy7re.zip -o tools.zip; fi
if [[ ! -f official-seeds.txt ]]; then curl -fL --retry 2 https://img.atcoder.jp/ahc040/seeds.txt -o official-seeds.txt; fi
echo '7dec6bd96ac23fec2b41c59ce39e0aadf799a31b90929313065040dfe1a0ad45  tools.zip' | sha256sum -c -
echo '1e93374aa02130a1167c2893f1904b4234a3b517d1e7b9d25022a9125ff3777d  official-seeds.txt' | sha256sum -c -
unzip -oq tools.zip
(cd tools; cargo build --locked --release)
tool="$work/tools/target/release"
g++ -std=c++23 "$ROOT/incumbent.cpp" -o run/incumbent
g++ -std=c++23 -DAHC040_MIXED=1 "$ROOT/incumbent.cpp" -o run/mixed
for it in nominal:1 robust:2 post:3; do
  g++ -std=c++23 -DAHC040_MODE="${it#*:}" -DAHC040_TRACE=1 "$ROOT/study_v1.cpp" -o "run/${it%:*}"
done
for it in fast:4 suffix:5 fresh:6; do
  g++ -std=c++23 -DAHC040_MODE="${it#*:}" -DAHC040_TRACE=1 "$ROOT/study.cpp" -o "run/${it%:*}"
done
g++ -std=c++23 "$ROOT/fast_mixed.cpp" -o run/fastbare
g++ -std=c++23 "$ROOT/suffix_rethread.cpp" -o run/suffixbare
g++ -std=c++23 "$ROOT/replay.cpp" -o run/replay
g++ -std=c++23 "$ROOT/unit_test.cpp" -o run/unit_test
g++ -std=c++23 -DAHC040_MIXED=1 "$ROOT/same_work.cpp" -o run/same_work
if [[ "$cpu" == none ]]; then
  run/unit_test
  run/same_work check 1400
else
  taskset -c "$cpu" run/unit_test
  taskset -c "$cpu" run/same_work check 1400
fi
python3 "$ROOT/speed.py" run/same_work "$cpu" | tee run/fixed_speed.csv
RUN=(python3 "$ROOT/run.py" "$tool" run --cpu "$cpu" --official-seeds official-seeds.txt)
"${RUN[@]}" dev --arms incumbent,mixed,nominal,robust,post
mv run/dev run/dev_v1
"${RUN[@]}" dev --arms mixed,fast,fresh,suffix
"${RUN[@]}" holdout --arms incumbent,mixed,nominal,robust,post,fast,fresh,suffix
"${RUN[@]}" edge --arms mixed,fast,fresh,suffix
"${RUN[@]}" bare --arms fastbare,suffixbare
for variant in fastbare suffixbare; do
  python3 "$ROOT/independent_session.py" "run/$variant" run/bare "$cpu"
done | tee run/live-independent.csv
python3 "$ROOT/compare.py" run | tee run/analysis.txt
