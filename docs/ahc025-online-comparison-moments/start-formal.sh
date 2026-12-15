#!/usr/bin/env bash
set -euo pipefail
p="$(cd "$(dirname "$0")" && pwd)"
t="$(realpath "$1")"; official="$(realpath "$2")"; cases="$(realpath "$3")"; old="$(realpath "$4")"
b="$(realpath "$5")"; cpu="$6"; out="$(realpath -m "$7")"
(cd "$p" && sha256sum -c results/frozen.sha256 --quiet)
mkdir -p "$out"
bash "$p/worker.sh" "$t" "$cases" "$official/inputs" "$out/paired" "$cpu" "incumbent=$b/incumbent" "candidate=$b/candidate"
python3 -B "$p/audit.py" "$official" "$cases" "$old" "$out/paired" "$out/audit"
