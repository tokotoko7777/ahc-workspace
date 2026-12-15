#!/usr/bin/env bash
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")" && pwd)
mode=${1:-check}
if [[ "$mode" == check ]]; then
  (cd "$here"; sha256sum -c SHA256SUMS)
  exit
fi
work=$(realpath -m "${2:?output/work directory required}")
gen=$(realpath "${3:?official gen binary required}")
vis=$(realpath "${4:?official vis binary required}")
mkdir -p "$work"; cd "$work"
if [[ "$mode" == formal ]]; then
  official=$(realpath "${5:?official cache directory required; see OFFICIAL_EVIDENCE.md}")
  prior=$(realpath "${6:?prior same-case audit directory required; see README.md}")
  shards=${7:-1}
  g++ -std=gnu++23 "$here/candidate.cpp" -o "$work/frozen"
  mkdir -p "$work/system/in"
  if ! compgen -G "$work/system/in/*.txt" >/dev/null; then
    (cd "$work/system"; "$gen" "$official/system-seeds.txt")
  fi
  # Serial invocation is the default and can take ~1 hour.
  # Parallelism, if used, must dedicate a CPU per case worker.
  pids=()
  for ((i=0;i<shards;++i)); do
    cmd=(python3 "$here/replay.py" "$vis" "$work/system/in" "$official/system-seeds.txt"
       "$work/system/audit-$i.csv" "candidate=$work/frozen" --shards "$shards" --shard "$i")
    if [[ "$shards" == 1 ]]; then
      "${cmd[@]}"
    else
      taskset -c "$i" "${cmd[@]}" & pids+=("$!")
    fi
  done
  for pid in "${pids[@]}"; do wait "$pid"; done
  python3 "$here/audit.py" "$official" "$prior" "$work/system/in" "$work/system" "$work/audit"
  exit
fi
g++ -std=gnu++23 -DAHC023_GATE_DIAGNOSTICS "$here/incumbent.cpp" -o incumbent
g++ -std=gnu++23 -DAHC023_GATE_DIAGNOSTICS -DGRAPH_MS=470 "$here/incumbent.cpp" -o control
g++ -std=gnu++23 -DAHC023_GATE_DIAGNOSTICS "$here/candidate.cpp" -o candidate
g++ -std=gnu++23 "$here/test_boundary.cpp" -o test_boundary
./test_boundary
if [[ "$mode" == held ]]; then
  mkdir -p held
  (cd held; "$gen" "$here/seeds/held.txt")
  python3 "$here/replay.py" "$vis" held/in "$here/seeds/held.txt" held.csv base=./incumbent extra_graph=./control paired260=./candidate
  python3 "$here/summary.py" base held.csv
elif [[ "$mode" == fixed ]]; then
  mkdir -p kernel
  (cd kernel; "$gen" "$here/seeds/kernel.txt")
  flags=(-DBOUNDARY_ARMS=2)
  g++ -std=gnu++23 "${flags[@]}" -DBOUNDARY_SHARE=0 "$here/fixed_boundary.cpp" -o fixed_single
  g++ -std=gnu++23 "${flags[@]}" -DBOUNDARY_SHARE=1 "$here/fixed_boundary.cpp" -o fixed_paired
  python3 "$here/test_fixed.py" kernel/in incumbent fixed_single fixed_paired "$vis" fixed.csv
  if [[ -f "$here/fixed_global.cpp" ]]; then
    g++ -std=gnu++23 -DGLOBAL_PHASE_SHARE=0 "$here/fixed_global.cpp" -o global_single
    g++ -std=gnu++23 "$here/fixed_global.cpp" -o global_paired
    python3 "$here/test_fixed.py" kernel/in incumbent global_single global_paired "$vis" fixed_global.csv
  fi
else exit 2
fi
