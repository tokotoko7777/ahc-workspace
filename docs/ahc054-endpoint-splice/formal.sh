#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
tools=$(realpath "$1");arc=$(realpath "$2");real=$(realpath "$3");prior=$(realpath "$4");sol=$(realpath "$5");replay=$(realpath "$6")
mkdir -p "$7";out=$(realpath "$7")
cpus=${8:?CPU ids separated by commas}
if [[ ! -e "$out/inputs" ]];then ln -s "$real" "$out/inputs";else [[ "$(realpath "$out/inputs")" == "$real" ]];fi
ranks="$arc/official-ranks.json";inputs="$arc/official-inputs.csv";seeds="$arc/official-seeds.txt";scores="$arc/official-scores.csv"
python3 -B "$here/audit.py" "$tools/gen" "$tools/tester" "$replay" "$seeds" "$inputs" "$scores" "$ranks" "$out" \
  --binary "$sol" --source "$here/candidate.cpp" --cores "$cpus"
python3 -B "$here/joint_rank.py" "$arc" "$real" "$out/common" "prior=$prior" "candidate=$out"
