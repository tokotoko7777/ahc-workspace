set -euo pipefail
taskset -pc 8 $$
python3 embed.py 14 solver.cpp
python3 embed.py 0 matched.cpp
sed -i 's/^#define FJ_PLAN 2$/#define FJ_PLAN 0/' matched.cpp
sha256sum solver.cpp matched.cpp
for v in solver matched;do
 g++ -std=gnu++23 $v.cpp -o build/$v
done
python3 run.py dev-d2-natural joined-A solver matched
python3 run.py dev-d2-B joined-B solver matched
python3 - <<'PY'
import differences as dc
for suffix,panel in [('A','d2-dev-04'),('B','d2-B')]:
 d=dc.read([panel,'joined-'+suffix])
 print(suffix,len(d['solver']))
 for a,b in [('solver','bank14'),('matched','joint')]:
  assert set(d[a])==set(d[b])
  for i,t in d[a].items():
   assert all(t[k]==d[b][i][k]for k in ('input_sha256','output_sha','score','answer_sha'))
  print(a,b,'all matched')
 for a in ['second','matched','solver']:
  print(a,round(sum(float(z['cpu'])for z in d[a].values()),4),sum(int(z['Q'])-int(z['repeat'])for z in d[a].values()))
PY
