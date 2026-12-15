import csv,statistics as S,sys
from collections import defaultdict
for f in sys.argv[1:]:
 a=defaultdict(dict)
 for r in csv.DictReader(open(f)):a[r['arm']][r['seed']]=r
 if not a:continue
 ref=next((k for k in ('blind0','dev0','full0','baseline') if k in a),next(iter(a)))
 print(f,ref)
 for arm,d in sorted(a.items()):
  z=[int(r['score'])-int(a[ref][k]['score']) for k,r in d.items() if k in a[ref]]
  cnt=lambda c:sum(int(r[c] or 0) for r in d.values() if c in r)
  t=[float(r['wall']) for r in d.values()]
  print(dict(arm=arm,n=len(d),score=cnt('score'),wtl=[sum(x>0 for x in z),sum(x==0 for x in z),sum(x<0 for x in z)],wall_max=max(t),wall_median=S.median(t),accepted=cnt('accepted'),moved=cnt('moved'),paired=cnt('paired'),tested=cnt('tested'),timeout=cnt('timeout_turns')))
