"""Read the fixed development traces only. No genuine contest test files."""
from pathlib import Path
import gzip,csv,json,hashlib
high=Path('../extra-research/high')
columns='pools strict_pool physical additional asked_additional paid_marks_additional cross_calls cross_marks moved moved_additional'.split()
summary={};diag=[]
for arm in ('cross','anchors','tape'):
 stats=[]
 for i in range(72):
  f=high/'A'/'lattice'/arm/f'{i:04}.log.gz'
  err=gzip.decompress(f.read_bytes())
  rows=[x for x in err.splitlines()if x.startswith(b'H25C ')]
  assert len(rows)==1
  r=dict(zip(columns,map(int,rows[0].split()[1:]),strict=True));stats.append(r)
  diag.append(dict(arm=arm,file=f'{i:04}',**r))
 summary[arm]={x:sum(r[x]for r in stats)for x in columns}
with Path('checks/anchor-counters.csv').open('w')as f:
 w=csv.DictWriter(f,fieldnames=diag[0],lineterminator='\n');w.writeheader();w.writerows(diag)
x={}
for name,tag1,a,tag2,b in [('f1-B','B-fast','exact','B-fast','f1'),('sort-A','A-mix','direct','A-mix','step39'),('f1-A','A-scale','exact','A-mix','f1')]:
 def get(tag,arm):
  return [z for z in csv.DictReader(open('results/'+tag+'.csv'))if z['arm']==arm]
 l,r=get(tag1,a),get(tag2,b)
 assert all(m['input_sha256']==n['input_sha256']for m,n in zip(l,r,strict=True))
 same=sum(m['output_sha']==n['output_sha']for m,n in zip(l,r,strict=True))
 assert len(l)==same
 x[name]=dict(same=same,total=len(l),old=sum(float(z['cpu'])for z in l),new=sum(float(z['cpu'])for z in r))
Path('checks/engineering.json').write_text(json.dumps(dict(trace=summary,timing=x),indent=2)+'\n')
print(summary['anchors'],x)
