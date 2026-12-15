#!/usr/bin/env bash
set -euo pipefail
# bash reproduce.sh check
# bash reproduce.sh {local|speed|formal} TOOLS WORK OFFICIAL_DATA [CPU_LIST] [REFERENCE_CASE_TABLES]
here=$(cd "$(dirname "$0")" && pwd)
mode="${1:-check}"
if [[ "$mode" == check ]];then cd "$here";sha256sum -c SHA256SUMS;exit;fi
tools=$(realpath "${2:?extracted official tools}")
mkdir -p "${3:?external work directory}"
out=$(realpath "$3")
data=$(realpath "${4:?official data (seeds,inputs,scores,ranks)}")
pin=()
CPUS="${5:-0}"
read -r -a cpus <<< "$CPUS"
if [[ ${#cpus[@]} == 1 ]];then pin=(taskset -c "${cpus[0]}");fi
if [[ ! -x "$tools/target/release/tester" ]];then
 cargo build --manifest-path "$tools/Cargo.toml" --release --locked --bins
fi
gen="$tools/target/release/gen"
g++ -std=gnu++23 "$here/candidate.cpp" -o "$out/candidate"
case "$mode" in
local)
 for spec in 'baseline -DAHC022_LAYOUT=0 -DAHC022_AMPLITUDE_RESERVE=4700'    'extra_queries -DAHC022_LAYOUT=0 -DAHC022_AMPLITUDE_RESERVE=4700 -DAHC022_EXTRA_RISK=1'    'more_amp -DAHC022_LAYOUT=0' 'local_safe -DAHC022_AMPLITUDE_RESERVE=4700';do
  read -r -a z <<< "$spec"
  g++ -std=gnu++23 "${z[@]:1}" "$here/candidate.cpp" -o "$out/${z[0]}"
 done
 mkdir -p "$out/local"
 for q in hold extra stress;do
  python3 -B "$here/generate.py" "$gen" "$data/seeds" "$out/$q" "$q"
  cmp "$out/$q/meta.csv" "$here/seeds/$q.csv"
  "${pin[@]}" python3 -B "$here/measure.py" "$tools" "$out/$q/in" "$out/$q/meta.csv" "$out/local/$q-0.csv"     "baseline=$out/baseline" "extra_queries=$out/extra_queries" "more_amp=$out/more_amp"     "local_safe=$out/local_safe" "candidate=$out/candidate" --vary-placement
 done
 python3 -B "$here/summarize_gate.py" "$out/local"
 ;;
speed)
 python3 -B "$here/generate.py" "$gen" "$data/seeds" "$out/work" work
 cmp "$out/work/meta.csv" "$here/seeds/work.csv"
 for pair in 'plain 0' 'vector 1';do
   read -r label simd <<< "$pair"
   g++ -std=gnu++23 -DAHC022_LAYOUT=1 -DAHC022_AMPLITUDE_RESERVE=4700 -DAHC022_ROW_SIMD="$simd" "$here/gap_probe.cpp" -o "$out/$label"
 done
 "${pin[@]}" python3 -B "$here/speed_trace.py" "$tools" "$out/plain" "$out/vector" "$out/work/in" "$out/work/meta.csv" "$out/closure-work.csv"
 g++ -std=gnu++23 "$here/unit_gap.cpp" -o "$out/unit_gap"
 g++ -std=gnu++23 "$here/unit_channel.cpp" -o "$out/unit_channel"
 "${pin[@]}" "$out/unit_gap"
 "${pin[@]}" "$out/unit_channel"
 ;;
formal)
 tables="$(realpath "${6:-$here/results/authentic}")"
 mkdir -p "$out/original"
 (cd "$out/original" && "$gen" "$data/seeds" > generated.csv)
 python3 -B "$here/extract_reference.py" "$tables" "$out/prior"
 bash "$here/formal_workers.sh" "$tools" "$out/original/in" "$data/inputs" "$out/formal" "$out/candidate" "$CPUS"
 python3 -B "$here/audit.py" "$data" "$out/original/in" "$out/prior" "$out/audit" --run "$out/formal"
 ;;
*) exit 2;;
esac
