#!/usr/bin/env bash
set -euo pipefail
python3 stage/cases.py run/tetrafixed-public tetrafixed-public --count 2 --K 4 --T 60000 --D 700
sha256sum stage/{TETRA_FIXED_PROTOCOL.md,tetra48.hpp,test_tetra48.cpp,tetra48_bench.cpp} run/tetrafixed-public/meta.csv >stage/tetra-fixed-frozen.sha256
sha256sum -c stage/tetra-fixed-frozen.sha256
g++ -std=c++23 stage/test_tetra48.cpp -o bin/test_tetra48
g++ -std=c++23 stage/tetra48_bench.cpp -o bin/tetra48_bench
python3 - <<'PY'
from pathlib import Path
import subprocess,time,resource,json
t=time.perf_counter()
r=subprocess.run(['bin/test_tetra48'],capture_output=True,check=True,timeout=30)
elapsed=time.perf_counter()-t
d=resource.getrusage(resource.RUSAGE_CHILDREN)
Path('run/tetra_exact_unit.txt').write_bytes(r.stdout)
log=dict(wall=elapsed,cpu=d.ru_utime+d.ru_stime,max_rss_kib=d.ru_maxrss)
Path('run/tetra_exact_unit_metrics.json').write_text(json.dumps(log,indent=2)+'\n')
print(r.stdout.decode(),log,flush=True)
PY
mkdir -p run/tetra-bench
raw=(run/tetrafixed-public/in/*.txt)
for q in 38 95; do
 for cap in full caps; do bin/tetra48_bench accuracy "$q" "$cap" 1 "${raw[@]}"; done
done | tee run/tetra-bench/accuracy.tsv
{
 printf 'mode\tq\tcaps\trepeat_or_ms\tfixtures\tn\tcpu\twall\trss\tfingerprint\n'
 for q in 19 38 95; do
  for c in full caps; do
   for f in brute two fixed adaptive adaptive fixed two brute; do bin/tetra48_bench "$f" "$q" "$c" 3 "${raw[@]}"; done
  done
 done
} >run/tetra-bench/fixed.tsv
{
 printf 'mode\tq\tcaps\trepeat_or_ms\tfixtures\tn\tcpu\twall\trss\tfingerprint\n'
 for q in 19 95; do
  for c in full caps; do
   for f in brute adaptive adaptive brute; do bin/tetra48_bench "$f" "$q" "$c" -100 "${raw[@]}"; done
  done
 done
} >run/tetra-bench/cpu100.tsv
python3 - <<'PY'
from pathlib import Path
import csv,collections as C,statistics as S,json
root=Path('run/tetra-bench')
data=list(csv.DictReader((root/'fixed.tsv').open(),delimiter='\t'))
assert len(data)==48
rate=list(csv.DictReader((root/'cpu100.tsv').open(),delimiter='\t'));assert len(rate)==16
results={}
for rows in (data,rate):
 g=C.defaultdict(list)
 for x in rows:g[x['q'],x['caps']].append(x)
 typ='fixed' if rows is data else 'cpu100'
 out={}
 for k,r in g.items():
  if rows is data:assert len({z['fingerprint'] for z in r})==1 and all(int(z['fixtures'])*3==int(z['n']) for z in r)
  modes=C.defaultdict(list)
  for z in r:modes[z['mode']].append(z)
  m={}
  for key,V in modes.items():
   assert len(V)==2
   m[key]=dict(cpu_ms=1000*S.median(float(x['cpu']) for x in V),wall_ms=1000*S.median(float(x['wall']) for x in V),
               n=S.median(int(x['n']) for x in V),max_rss_kib=max(int(x['rss']) for x in V))
  out['/'.join(k)]=dict(arms=m,relative_rate=(m['adaptive']['n']/m['adaptive']['cpu_ms'])/(m['brute']['n']/m['brute']['cpu_ms']))
 results[typ]=out
print(json.dumps(results,indent=2));(root/'summary.json').write_text(json.dumps(results,indent=2)+'\n')
PY
