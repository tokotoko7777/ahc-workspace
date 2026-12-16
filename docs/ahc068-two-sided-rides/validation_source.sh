#!/usr/bin/env bash
set -euo pipefail
date -u
while [[ ! -s publication/dev-final-long.json || ! -s publication/dev-final-long-vs-speed.json ]]; do sleep 3; done
if [[ ! -f publication/CANDIDATE_FREEZE.txt ]]; then
 # Only the shared final DEVELOPMENT table is read. No holdout score exists yet.
 python3 - <<'PY'
import json,shutil,datetime,hashlib
from pathlib import Path
p=Path('publication')
r=json.loads((p/'dev-final-long.json').read_text())['dev-final-long']
assert all(x['overall']['n']==36 for x in r.values())
paths={'dual':'dual-tape.cpp','dualrich':'dual-tape-rich.cpp','expand':'expand-dual.cpp','otherparent':'expand-suffix.cpp'}
eligible=[(r[k]['overall']['scores'][1], -r[k]['overall']['max_s'],k) for k in paths if r[k]['overall']['max_s']<1.85]
pts,ms,k=max(eligible);name=paths[k]
shutil.copyfile(p/name,p/'candidate.cpp')
now=datetime.datetime.now(datetime.UTC).isoformat()
sha=hashlib.sha256((p/'candidate.cpp').read_bytes()).hexdigest()
(p/'CANDIDATE_FREEZE.txt').write_text(f'{now}\nsource={name}\narm={k}\nlast_development_points={pts}\nmax_wall_s={-ms}\nsha256={sha}\nNo holdout, stress or public100 results opened before freeze.\n')
PY
fi
cat publication/CANDIDATE_FREEZE.txt
g++ -std=gnu++23 publication/candidate.cpp -o run/candidate
g++ -std=gnu++23 -DAHC068_TEST_ROUTES=14 publication/candidate.cpp -o run/candidate-fixed
sed 's/^#define AHC068_SUFFIX_REUSE 1$/#define AHC068_SUFFIX_REUSE 0/' publication/candidate.cpp > run/candidate-whole.cpp
g++ -std=gnu++23 -DAHC068_TEST_ROUTES=14 run/candidate-whole.cpp -o run/candidate-whole
sed 's/^#define AHC068_TIMING_DIAG 1$/#define AHC068_TIMING_DIAG 0/' publication/candidate.cpp > run/candidate-no-counters.cpp
g++ -std=gnu++23 -DAHC068_TEST_ROUTES=14 run/candidate-no-counters.cpp -o run/candidate-no-counters
v=official/target/release/vis
python3 -B publication/bench.py "$v" run/fixed publication/finalist-fixed.csv old=run/candidate-whole finalist=run/candidate-fixed counters_off=run/candidate-no-counters --scoring fixed --max-t 12 --cpu 2 --resume >> run/finalist-fixed.log
python3 -B publication/summary.py publication/finalist-fixed.csv --out publication/finalist-fixed.json
python3 - <<'PY'
import json
x=json.load(open('publication/finalist-fixed.json'))['finalist-fixed']
assert all(a['overall']['n']==a['overall']['identical']==24 for a in x.values()),x
PY
for phase in holdout stress; do
  python3 -B publication/bench.py "$v" "run/$phase" "publication/$phase.csv" old=run/frozen speed=run/long-fast-frontier extra=run/extra-fast1810 finalist=run/candidate --cpu 2 --resume >> "run/$phase.log"
  python3 -B publication/summary.py "publication/$phase.csv" --out "publication/$phase.json"
  python3 -B publication/summary.py "publication/$phase.csv" --old speed --out "publication/$phase-vs-speed.json"
  python3 -B publication/summary.py "publication/$phase.csv" --old extra --out "publication/$phase-vs-extra.json"
done
python3 -B publication/gate.py publication > publication/GATE_RESULT.json
# Report the already frozen candidate on public examples after judging the unseen sets.
python3 -B publication/bench.py "$v" run/official100 publication/public100.csv old=run/frozen speed=run/long-fast-frontier finalist=run/candidate --cpu 2 --resume >> run/public100.log
python3 -B publication/summary.py publication/public100.csv --out publication/public100.json
python3 -B publication/summary.py publication/public100.csv --old speed --out publication/public100-vs-speed.json
date -u
