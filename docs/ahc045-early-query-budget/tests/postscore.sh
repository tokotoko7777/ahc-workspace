#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"/..
numeric=${1:?numeric score archive directory}
old=${2:-}
sha256sum -c checkpoints/AUTHENTIC.sha256
python3 tests/check_compact.py "$numeric"
if [[ ! -f authentic/audit/prior-prefix.csv && -d "$old" ]]; then
 python3 tests/prior_prefix.py authentic/audit --prior-rows "$old"
fi
if [[ -s authentic/audit/prior-prefix.csv ]]; then
 python3 tests/prior_prefix.py authentic/audit
fi
python3 tests/leader_gap.py authentic/audit
if [[ -s authentic/audit/prior-prefix.json ]];then
 sha256sum authentic/audit/{prior-prefix.csv,prior-prefix.json,leader-gap.csv} >checkpoints/AUTHENTIC_PREFIX.sha256
else
 sha256sum authentic/audit/leader-gap.csv >checkpoints/AUTHENTIC_PREFIX.sha256
fi
sha256sum -c checkpoints/AUTHENTIC_PREFIX.sha256
