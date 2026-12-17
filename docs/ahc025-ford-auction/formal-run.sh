set -eu
# Archive directory and exact previously published ahc025-polar-residue/formal/ranked directory.
archive=$1;prior=$2;cpu=${3:-8}
taskset -pc "$cpu" $$
echo "formal outside wait $(date -u +%FT%TZ)"
flock -x "${AHC_LOCK:-/workspace/shared/ahc-matched-benchmark.lock}" python3 formal.py "$archive" "$prior" --cpu "$cpu"
echo "formal lock released $(date -u +%FT%TZ)"
python3 second_rank.py "$archive"/scores formal/ranked --out formal/independent.json
