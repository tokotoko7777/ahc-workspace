#!/usr/bin/env bash
set -euo pipefail
p=$(cd "$(dirname "$0")" && pwd)
python3 -B "$p/verify_pack.py" "$p" "${1:?unpacked raw evidence directory}"
