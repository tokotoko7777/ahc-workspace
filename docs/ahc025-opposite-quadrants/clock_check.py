"""Describe observed transcript differences; no retries or adjusted score."""
from pathlib import Path
from run import sha
import csv,json,gzip
rows=list(csv.DictReader(Path('results/speed-A.csv').open()))
def fetch(r):
 v=gzip.decompress(Path('out/speed-A',r['arm'],r['rep']+'-'+r['file']+'.txt.gz').read_bytes())
 assert sha(v)==r['output_sha']
 return v.splitlines()
ref={r['file']:r for r in rows if r['arm']=='base'and r['rep']=='0'}
diff=[]
for r in rows:
 a=ref[r['file']]
 if r['output_sha']==a['output_sha']:continue
 x,y=fetch(a),fetch(r)
 start=next(k for k,(u,v)in enumerate(zip(x,y,strict=True))if u!=v)
 assert len(x)==len(y)==int(r['Q'])+1
 diff.append(dict(file=r['file'],rep=r['rep'],arm=r['arm'],N=r['N'],D=r['D'],Q=r['Q'],wall=r['wall'],same_prefix=start,
                  distinct_old_suffix=len(set(x[start:-1])),distinct_new_suffix=len(set(y[start:-1])),
                  all_padding=all(v==b'1 1 0 1'for v in y[start:-1]),same_answer=x[-1]==y[-1],old_score=a['score'],new_score=r['score']))
Path('checks/clock.json').write_text(json.dumps(diff,indent=2)+'\n');print(diff)
