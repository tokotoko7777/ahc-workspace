#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
(cd source;sha256sum -c SHA256SUMS)
g++ -std=gnu++23 source/old.cpp -o "$w/old"
g++ -std=gnu++23 source/new.cpp -o "$w/new"
PYTHONPYCACHEPREFIX="$w/py" python3 -m py_compile rank.py rank_vector.py verify_pack.py bench.py run_shard.py
