set -eu
cpu=${1:-8}
taskset -pc "$cpu" $$
echo "hold waiting $(date -u +%FT%TZ)"
flock -x "${AHC_LOCK:-/workspace/shared/ahc-matched-benchmark.lock}" python3 hold.py "$cpu"
echo "hold released $(date -u +%FT%TZ)"
