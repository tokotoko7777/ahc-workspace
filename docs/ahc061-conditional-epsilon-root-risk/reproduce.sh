#!/usr/bin/env bash
set -euo pipefail
# bash reproduce.sh check
# bash reproduce.sh {local|proof|formal} TOOLS WORK OFFICIAL_FILES [CPUS] [OLD_CASE_TABLES]
here=$(cd "$(dirname "$0")" && pwd)
mode="${1:-check}"
if [[ "$mode" == check ]];then cd "$here";sha256sum -c SHA256SUMS;exit;fi
tools=$(realpath "${2:?official tool dir}")
mkdir -p "${3:?work}"
out=$(realpath "$3");off=$(realpath "${4:?official sources seeds,metadata,historical,rank}")
gen="$tools/target/release/gen";tester="$tools/target/release/tester"
if [[ ! -x "$gen" || ! -x "$tester" ]];then cargo build --manifest-path "$tools/Cargo.toml" --release --locked --bin gen --bin tester;fi
cpus="${5:-0}"
read -r -a cpu <<< "$cpus"
pin=(); [[ ${#cpu[@]} != 1 ]]||pin=(taskset -c "$cpus")
g++ -std=gnu++23 "$here/candidate.cpp" -o "$out/candidate"
g++ -std=gnu++23 "$here/incumbent.cpp" -o "$out/old"
case "$mode" in
local)
  g++ -std=gnu++23 -DINTEGRATE_EPS=0 -DEXACT_ROOT=0 -DADAPT_ROOT=0 -DEXTRA_FINAL=95 "$here/candidate.cpp" -o "$out/more"
  g++ -std=gnu++23 "$here/adaptive_prior.cpp" -o "$out/adapt"
  g++ -std=gnu++23 -DEXACT_ROOT=0 "$here/candidate.cpp" -o "$out/eps_only"
  g++ -std=gnu++23 -DINTEGRATE_EPS=0 "$here/candidate.cpp" -o "$out/root_only"
  g++ -std=gnu++23 -DINTEGRATE_EPS=0 "$here/calibrate_event.cpp" -o "$out/e_old"
  g++ -std=gnu++23 "$here/calibrate_event.cpp" -o "$out/e_new"
  mkdir -p "$out/res"
  for x in hold extra;do
    python3 -B "$here/generate.py" "$gen" "$off/seeds" "$out/$x" "$x"
    cmp "$out/$x/meta.csv" "$here/seeds/$x.csv"
    "${pin[@]}" python3 -B "$here/compare.py" "$tester" "$out/$x/in" "$out/$x/meta.csv" "$out/res/$x-0.csv"       "old=$out/old" "more=$out/more" "adapt=$out/adapt" "eps_only=$out/eps_only" "root_only=$out/root_only" "candidate=$out/candidate"
  done
  "${pin[@]}" python3 -B "$here/calibrate_events.py" "$tester" "$out/old" "$out/hold" "$out/e_old" "$out/e_new" "$out/res/calibration.csv"
  python3 -B "$here/aggregate_calibration.py" "$out/res/calibration.csv" > "$out/res/calibration.json"
  python3 -B "$here/held_gate.py" "$out/res"
 ;;
proof)
  python3 -B "$here/generate.py" "$gen" "$off/seeds" "$out/fixed" fixed
  cmp "$out/fixed/meta.csv" "$here/seeds/fixed.csv"
  g++ -std=gnu++23 "$here/unit_moments.cpp" -o "$out/unit_moments"
  g++ -std=gnu++23 "$here/unit_shock.cpp" -o "$out/unit_shock"
  "${pin[@]}" "$out/unit_moments"
  for p in "$out"/fixed/in/*.txt;do "${pin[@]}" "$out/unit_shock" <"$p";done
  g++ -std=gnu++23 "$here/calibrate_probe.cpp" -o "$out/probe_old"
  g++ -std=gnu++23 -DEPS_ALIAS=1 "$here/calibrate_probe.cpp" -o "$out/probe_new"
  "${pin[@]}" python3 -B "$here/fixed_alias.py" "$tester" "$out/old" "$out/fixed" "$out/probe_old" "$out/probe_new" "$out/fixed-alias.csv"
 ;;
formal)
  oldcases=$(realpath "${6:-$here/results/authentic}")
  mkdir -p "$out/official"
  "$gen" "$off/seeds" -v -d "$out/official" > "$out/metadata"
  cmp "$off/metadata" "$out/metadata"
  python3 -B "$here/extract_reference.py" "$oldcases" "$out/prior"
  bash "$here/workers.sh" "$tester" "$out/official" "$off/metadata" "$out/formal" "$out/candidate" "$cpus"
  python3 -B "$here/audit_rank.py" "$off" "$out/official" "$out/prior" "$out/audit" "$out/formal"
 ;;
*) exit 2;;
esac
