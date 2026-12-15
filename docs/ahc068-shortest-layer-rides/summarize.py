import csv,sys,statistics as S
from collections import defaultdict
for f in sys.argv[1:]:
 a=defaultdict(dict)
 for r in csv.DictReader(open(f)):a[r['arm']][r['seed']]=r
 ref=next((r for r in ('blind0','bdev0','dev0','full0') if r in a),next(iter(a)))
 print(f,ref)
 for arm,rows in sorted(a.items()):
  ms=[float(r['elapsed_ms']) for r in rows.values()]
  d=[int(r['turns'])-int(a[ref][k]['turns']) for k,r in rows.items() if k in a[ref]]
  print(dict(arm=arm, n=len(rows),turns=sum(int(r['turns']) for r in rows.values()),score=sum(int(r['score']) for r in rows.values()),max_ms=max(ms),med_ms=S.median(ms),wtl=[sum(x<0 for x in d),sum(x==0 for x in d),sum(x>0 for x in d)],sweeps=sum(int(r.get('sweeps') or 0) for r in rows.values()),prefix=sum(int(r.get('prefix') or 0) for r in rows.values()),fused=sum(int(r.get('fused') or 0) for r in rows.values())))
