
#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 5 && $# != 6 ]];then
  echo 'usage: formal.sh official_cache prior_audit official_vis authentic_inputs work [cpu_list]' >&2;exit 2
fi
here="$(cd "$(dirname "$0")" && pwd)"
cache=$(realpath "$1"); prior=$(realpath "$2"); vis=$(realpath "$3"); original=$(realpath "$4")
mkdir -p "$5"
run=$(realpath "$5")
IFS=, read -ra cores <<<"${6:-2,3,4,5,6,7,8}"
export here cache vis original run
[[ "$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["passed"])' "$here/GATE_RESULT.json")" == True ]]
grep "^$(sha256sum "$here/candidate.cpp"|awk '{print $1}')" "$here/CANDIDATE_FREEZE.txt"
g++ -std=gnu++23 "$here/candidate.cpp" -o "$run/candidate"
if [[ ! -f "$run/validated-input.sha" ]];then
  PYTHONDONTWRITEBYTECODE=1 python3 - "$cache" "$prior" "$original" "$here" <<'PY'
from pathlib import Path
import sys,hashlib,csv
cache,prior,source,here=map(Path,sys.argv[1:])
sys.path.insert(0,str(here))
from audit import verify_official,allrows
m,winner,best,rank=verify_official(cache)
p=allrows(prior.glob('cases-*.csv'),'file')
for i,row in p.items():
 assert hashlib.sha256((source/f'{i:04}.txt').read_bytes()).hexdigest()==row['input_sha256']
print('All 2,000 official inputs, seeds, rule and scores verified.')
PY
  sha256sum "$here/candidate.cpp" > "$run/validated-input.sha"
fi
sha256sum --quiet -c "$run/validated-input.sha"
mkdir -p "$run/claims"
# Quarantined claims from an interrupted transfer are not auto-deleted while
# another invocation is live. A crashed worker releases its own claim.
worker(){
  local core=$1 shard name
  for shard in $(seq 0 79);do
    name=$(printf '%02d' "$shard")
    [[ -s "$run/audit-$name.csv" ]] && continue
    if mkdir "$run/claims/$name" 2>/dev/null;then
      (
        set -e; trap 'rm -rf "$run/claims/$name"' EXIT
        taskset -c "$core" python3 -B "$here/replay.py" "$vis" "$original" "$cache/system-seeds.txt" "$run/claims/$name/data.csv" candidate="$run/candidate" --shards 80 --shard "$shard" > "$run/worker-$name.log" 2>&1
        [[ $(wc -l <"$run/claims/$name/data.csv") -eq 26 ]]
        mv "$run/claims/$name/data.csv" "$run/audit-$name.csv"
      )
    fi
  done
}
jobs=()
for c in "${cores[@]}";do worker "$c" & jobs+=($!);done
for j in "${jobs[@]}";do wait "$j";done
python3 -B "$here/audit.py" "$cache" "$prior" "$original" "$run" "$here/authentic"
