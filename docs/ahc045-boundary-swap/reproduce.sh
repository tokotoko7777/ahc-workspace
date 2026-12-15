#!/usr/bin/env bash
set -euo pipefail
# ./reproduce.sh check
# ./reproduce.sh held|fixed|reserve|floor WORK OFFICIAL_GEN OFFICIAL_TESTER
# ./reproduce.sh formal WORK OFFICIAL_GEN OFFICIAL_TESTER OFFICIAL_CACHE PREVIOUS_AUDIT [CPU_COUNT]
dir=$(cd "$(dirname "$0")" && pwd)
mode=${1:-check}
if [[ "$mode" == check ]];then cd "$dir";sha256sum -c SHA256SUMS;exit;fi
out=$(realpath -m "${2:?work}")
gen=$(realpath "${3:?official gen}")
test=$(realpath "${4:?official tester}")
mkdir -p "$out";cd "$out"
g++ -std=gnu++23 "$dir/candidate.cpp" -o candidate
g++ -std=gnu++23 "$dir/incumbent.cpp" -o base
g++ -std=gnu++23 -DSWAP_MODE=0 "$dir/candidate.cpp" -o probes
g++ -std=gnu++23 -DSWAP_MODE=1 "$dir/candidate.cpp" -o singles
if [[ "$mode" == held ]];then
    "$gen" "$dir/seeds/hold.txt" -v -d in > meta.csv
    python3 "$dir/validate.py" "$test" in meta.csv held.csv base=./base probes=./probes candidate=./candidate singles=./singles
    python3 "$dir/summarize.py" base held.csv --split
    python3 "$dir/trace_questions.py" "$test" ./candidate in meta.csv recert.csv --count 10
elif [[ "$mode" == reserve ]];then
    "$gen" "$dir/seeds/reserve.txt" -v -d in > meta.csv
    g++ -std=gnu++23 "$dir/extra_prior.cpp" -o old_more
    python3 "$dir/validate.py" "$test" in meta.csv reserve.csv base=./base old_more=./old_more candidate=./candidate probes=./probes
    python3 "$dir/summarize.py" old_more reserve.csv --split
elif [[ "$mode" == floor ]];then
    "$gen" "$dir/seeds/extra.txt" -v -d in > meta.csv
    for i in 0 1;do
        python3 "$dir/floor_split.py" "$test" ./base ./candidate in meta.csv "floor-$i.csv" --shard "$i"
    done
    python3 - <<'EOF'
import csv,json
from collections import defaultdict, Counter
from pathlib import Path
ans = defaultdict(Counter)
for p in Path('.').glob('floor-?.csv'):
    for row in csv.DictReader(p.open()):
        for col in ('actual','fixed_floor','wiring_gap'):
            ans[row['arm']][col] += int(row[col])
ans['difference'] = {col: ans['candidate'][col]-ans['base'][col] for col in ans['base']}
print(json.dumps(ans,indent=2))
EOF
elif [[ "$mode" == fixed ]];then
    "$gen" "$dir/seeds/kernel.txt" -v -d in > meta.csv
    g++ -std=gnu++23 "$dir/unit_boundary.cpp" -o unit
    g++ -std=gnu++23 "$dir/bench_energy.cpp" -o bench
    ./unit
    python3 - <<'PY'
import subprocess
from pathlib import Path
for p in sorted(Path('in').glob('*.txt')):
    with p.open('rb') as f:
        first=f.readline();n=int(first.split()[0])
        public=first+f.readline()+b''.join(f.readline() for _ in range(n))
    z=subprocess.run(['./bench'],input=public,capture_output=True,check=True)
    print(p.stem,z.stdout.decode().strip())
PY
elif [[ "$mode" == formal ]];then
    data=$(realpath "${5:?official cache}")
    prior=$(realpath "${6:?previous audit table directory}")
    n=${7:-1}
    "$gen" "$data/seeds" -v -d in > meta.csv
    cmp meta.csv "$data/input"
    mkdir -p system; pids=()
    for ((i=0;i<n;++i));do
       cmd=(python3 "$dir/validate.py" "$test" in meta.csv "system/formal-$i.csv" candidate=./candidate --shards "$n" --shard "$i")
       if [[ "$n" == 1 ]];then "${cmd[@]}";else taskset -c "$i" "${cmd[@]}" & pids+=("$!");fi
    done
    for x in "${pids[@]}";do wait "$x";done
    python3 "$dir/audit.py" "$data" in system "$prior" audit
else exit 2;fi
