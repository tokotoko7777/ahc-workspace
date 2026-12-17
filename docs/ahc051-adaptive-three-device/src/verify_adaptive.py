import csv,hashlib,re,subprocess,sys,collections
from pathlib import Path
from independent import replay
vis=Path(sys.argv[1] if len(sys.argv)>1 else 'official/tools/target/release/vis').resolve()
tag='adaptive-mature18'
work=Path('run',tag); totals=collections.Counter()
rows=list(csv.DictReader(Path('results',tag+'.tsv').open(),delimiter='\t'));assert len(rows)==72
for r in rows:
 p=Path('run',r['cohort']); case=r['case']
 i=p/'in'/(case+'.txt')
 data=i.read_bytes()
 m=next(z for z in csv.DictReader((p/'meta.csv').open()) if z['file']==case)
 assert hashlib.sha256(data).hexdigest()==m['sha256'] and m['seed']==r['seed']
 o=work/f"{r['cohort']}.{case}.{r['arm']}.out"
 b=o.read_bytes()
 if r['arm']=='warm':assert b==Path('run','mature18',o.name).read_bytes()
 assert hashlib.sha256(b).hexdigest()==r['sha256']
 cost,reach=replay(data.splitlines(),b)
 z=subprocess.run([vis,i.resolve(),o.resolve()],check=True,cwd=work,capture_output=True)
 q=re.fullmatch(rb'Score = (\d+)\s*',z.stdout);assert q and int(q[1])==cost==int(r['cost'])
 assert reach==int(r['reach'])
 totals[r['arm']]+=cost
assert totals=={'warm':8856533145,'tree':8834785202,'diamond':8685718849,'union':8685718849}
print(tag,len(rows),dict(totals))
