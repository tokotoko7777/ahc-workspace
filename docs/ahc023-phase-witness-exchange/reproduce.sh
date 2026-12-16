
#!/usr/bin/env bash
set -euo pipefail
if [[ $# -lt 4 || $# -gt 5 ]];then
  echo 'usage: reproduce.sh OFFICIAL_BIN_DIR OFFICIAL_SEED_FILE WORK {smoke|kernel|held|development} [CPU]' >&2;exit 2
fi
bin="$(cd "$1" && pwd)"; seeds=$(realpath "$2")
mkdir -p "$3"; work="$(cd "$3" && pwd)"
mode=$4;cpu=${5:-2}
here="$(cd "$(dirname "$0")" && pwd)"
cd "$here"
for t in gen vis;do test -x "$bin/$t";done
case_files(){ python3 -B cohorts.py "$bin/gen" "$seeds" "$work" "$1"; cmp "$1.manifest.json" "$work/$1/manifest.json"; }
mkdir -p "$work/source" "$work/bin" "$work/results"
case $mode in
  smoke)
    case_files dev
    g++ -std=gnu++23 candidate.cpp -o "$work/bin/smoke"
    taskset -c "$cpu" "$work/bin/smoke" < "$work/dev/in/0000.txt" > "$work/results/smoke.out"
    (cd "$work/results"; "$bin/vis" "$work/dev/in/0000.txt" smoke.out)
    python3 -B - "$work/dev/in/0000.txt" "$work/results/smoke.out" <<'PY'
from pathlib import Path
from replay import replay
import sys
print(replay(*(Path(f).read_bytes() for f in sys.argv[1:])))
PY
    ;;
  kernel)
    for name in test_gate_atlas test_transactions test_paired test_certificate;do
      g++ -std=gnu++23 "$name.cpp" -o "$work/bin/$name"
      "$work/bin/$name"
    done
    ;;
  held|development)
    python3 -B freeze.py sources "$work/source"
    if [[ $mode == held ]];then
      names=(old speed hot extra candidate)
      stages=(holdout stress)
      cp candidate.cpp "$work/source/candidate.cpp"
    else
      names=(old hot speed anneal regional cert_greedy cert_hot adaptive adaptive_regional neutral)
      stages=(finaldev)
    fi
    arms=()
    for t in "${names[@]}";do
      g++ -std=gnu++23 "$work/source/$t.cpp" -o "$work/bin/$t"
      arms+=("$t=$work/bin/$t")
    done
    for phase in "${stages[@]}";do
      case_files "$phase"
      python3 -B bench.py "$bin/vis" "$work/$phase" "$work/results/$phase.csv" "${arms[@]}" --cpu "$cpu" --resume
      python3 -B summary.py "$work/results/$phase.csv" --out "$work/results/$phase.json"
      cp "$work/$phase/manifest.json" "$work/results/$phase.manifest.json"
    done
    if [[ $mode == held ]];then
      python3 -B gate.py "$work/results" > "$work/results/GATE_RESULT.json"
    fi
    ;;
  *) echo "Unknown mode $mode." >&2;exit 2;;
esac
