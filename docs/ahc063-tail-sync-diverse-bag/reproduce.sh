#!/usr/bin/env bash
set -euo pipefail
# bash reproduce.sh check
# bash reproduce.sh {held|recheck|fixed|formal} TOOLS_DIR WORK_DIR [CPU] [DATA_DIR] [PRIOR_CASE_TABLES]
here="$(cd "$(dirname "$0")" && pwd)"
mode="${1:-check}"
if [[ "$mode" == check ]];then cd "$here";sha256sum -c SHA256SUMS;exit;fi
tool="$(realpath "${2:?official tool dir}")"
if [[ ! -x "$tool/target/release/gen" || ! -x "$tool/target/release/vis" ]];then
 cargo build --manifest-path "$tool/Cargo.toml" --release --locked --bin gen --bin vis
fi
gen="$tool/target/release/gen";vis="$tool/target/release/vis"
mkdir -p "${3:?out}"
out="$(realpath "$3")"
pin=()
if [[ -n "${4:-}" ]];then pin=(taskset -c "$4");fi
g++ -std=gnu++23 "$here/incumbent.cpp" -o "$out/base"
g++ -std=gnu++23 "$here/candidate.cpp" -o "$out/candidate"
case "$mode" in
held)
 g++ -std=gnu++23 "$here/shortening_trial.cpp" -o "$out/shortening"
 g++ -std=gnu++23 -DSHORTCUT=0 -DDIVERSE_BAG=0 "$here/candidate.cpp" -o "$out/control"
 g++ -std=gnu++23 -DSHORTCUT=0 "$here/candidate.cpp" -o "$out/diverse"
 mkdir -p "$out/results"
 for spec in "hold 715835160 8 10 28" "extra 715835700 6 6 14";do
   read -r name seed low middle high <<< "$spec"
   python3 -B "$here/generate_cases.py" "$gen" "$out/$name" "$seed" "$low" "$middle" "$high"
   cmp "$out/$name/meta.csv" "$here/seeds/$name.csv"
   "${pin[@]}" python3 -B "$here/measure.py" "$vis" "$out/$name" "$out/$name/meta.csv" "$out/results/$name-0.csv"       "base=$out/base" "control=$out/control" "diverse_only=$out/diverse" "candidate=$out/shortening"
 done
 python3 -B "$here/held_gate.py" "$out/results"
 ;;
recheck)
 g++ -std=gnu++23 -DSHORTCUT=0 -DDIVERSE_BAG=0 "$here/candidate.cpp" -o "$out/control"
 mkdir -p "$out/recheck"
 for spec in "hold 715836420 9 11 28" "extra 715837060 6 10 16";do
   read -r name seed low middle high <<< "$spec"
   python3 -B "$here/generate_cases.py" "$gen" "$out/${name}2" "$seed" "$low" "$middle" "$high"
   cmp "$out/${name}2/meta.csv" "$here/seeds/${name}2.csv"
   "${pin[@]}" python3 -B "$here/measure.py" "$vis" "$out/${name}2" "$out/${name}2/meta.csv" "$out/recheck/$name-0.csv" \
       "base=$out/base" "control=$out/control" "candidate=$out/candidate"
 done
 python3 -B "$here/held_gate.py" "$out/recheck" --recheck
 ;;
fixed)
  python3 -B "$here/generate_cases.py" "$gen" "$out/dev" 715834620 4 6 14
  cmp "$out/dev/meta.csv" "$here/seeds/dev.csv"
  mkdir -p "$out/warm"
  # Timing-sensitive warm solves vary with the processor. For exact reproduction
  # of the saved fixed workload, use the supplied warm operations.
  cp "$here"/warm/*.txt "$out/warm/"
  for spec in "direct 0 0" "view 0 1" "compact 1 1" "countdown 2 1" "brute 2 1";do
    read -r label sync view <<< "$spec"
    op=()
    [[ "$label" != brute ]]||op+=(-DCHECK_SYNC)
    g++ -std=gnu++23 -DDIVERSE_BAG=0 -DSHORTCUT=0 -DWORK_PROBE -DTHIN_SYNC="$sync" -DREPLAY_VIEW="$view" "${op[@]}"       "$here/fixed_replay.cpp" -o "$out/re-fixed-$label"
  done
  "${pin[@]}" python3 -B "$here/fixed_replay.py" "$vis" "$out/dev" "$out/warm" "$out/fixed.csv"      "$out"/re-fixed-{direct,view,compact,countdown,brute} --strict
  g++ -std=gnu++23 "$here/differential.cpp" -o "$out/differential"
  "${pin[@]}" "$out/differential"
 ;;
formal)
  data="$(realpath "${5:?official local files seeds,metadata,historical,rank}")"
  prior="$(realpath "${6:?archived prior case-*.csv directory}")"
  mkdir -p "$out/rows"
  "$gen" "$data/seeds" -v -d "$out/official" > "$out/system-metadata.csv"
  cmp "$out/system-metadata.csv" "$data/metadata"
  "${pin[@]}" python3 -B "$here/measure.py" "$vis" "$out/official" "$data/metadata" "$out/rows/formal-0.csv" "candidate=$out/candidate"
  python3 -B "$here/formal_compare.py" "$data" "$prior" "$out/rows" "$out/audit"
 ;;
*) exit 2;;
esac
