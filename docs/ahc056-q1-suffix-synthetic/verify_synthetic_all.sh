#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
if (( $# != 2 )); then echo "usage: static-code-path theory-oracle-path" >&2; exit 2; fi
src=$(realpath "$1")
oracle=$(realpath "$2")
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
bash "$src/verify_when_approved.sh" | tee results/CPP_AND_RETENTION.txt
g++ -std=gnu++23 -I "$src" q1_artificial_bridge.cpp -o "$tmp/q1_artificial_bridge"
python3 -B crosscheck_partition.py "$tmp/q1_artificial_bridge" "$oracle" \
      | tee results/INDEPENDENT_PARTITION.json
