"""Public M/L bins only. The columns sum to a *common-minimum* point difference."""
from pathlib import Path
from collections import defaultdict
import argparse,csv,json,io
p=argparse.ArgumentParser()
p.add_argument('audit',type=Path)
a=p.parse_args()
parts=sorted(a.audit.glob('cases-*.csv'))
rows=[r for f in parts for r in csv.DictReader(f.open())]
s=json.loads((a.audit/'summary.json').read_text())
assert len(rows)==3000
def get(x):
    return next(f'{lo}-{hi}' for lo,hi in [(1,49),(50,149),(150,299),(300,400)] if lo<=x<=hi)
def qs(x):
    return next(f'{lo}-{hi}' for lo,hi in [(3,6),(7,10),(11,15)] if lo<=x<=hi)
def stats(z,key,bucket):
    records=[]
    for r in z:
        def q(name):
            cost=int(r[name]);d=int(r['mutual_basis'])
            return (2*10**9*d+cost)//(2*cost) if cost>0 else 0
        records.append((q('incumbent'),q('candidate'),q('nikaj_raw')))
    old=sum(x for x,y,t in records);new=sum(y for x,y,t in records);leader=sum(t for x,y,t in records)
    return dict(kind=key,band=bucket,n=len(z),old=old,new=new,leader=leader,old_to_new=new-old,
                still_short=leader-new,full_gap_pct=round(100*(leader-new)/s['common_candidate']['delta_to_nikaj'],4),
                above=sum(y>t for x,y,t in records),equal=sum(y==t for x,y,t in records),below=sum(y<t for x,y,t in records))
report=[stats(rows,'all','1..400')]
for kind,fn in [('M',lambda r:get(int(r['m']))),('L',lambda r:qs(int(r['l']))),('M-L',lambda r:get(int(r['m']))+' / '+qs(int(r['l'])))]:
    grouped=defaultdict(list)
    for r in rows:grouped[fn(r)].append(r)
    z=[stats(g,kind,b) for b,g in grouped.items()]
    for k in ['n','old','new','leader','old_to_new','still_short','above','equal','below']:
        assert sum(u[k] for u in z)==report[0][k]
    report.extend(sorted(z,key=lambda x:(-x['still_short'],x['band'])))
assert report[0]['new']==s['common_candidate']['score'] and report[0]['leader']==s['common_candidate']['nikaj'] and report[0]['old']==s['common_incumbent']['score']
f=io.StringIO();w=csv.DictWriter(f,fieldnames=list(report[0]),lineterminator='\n')
w.writeheader();w.writerows(report);data=f.getvalue()
target=a.audit/'leader-gap.csv'
if target.exists():assert target.read_text()==data
else:target.write_text(data)
print(data)
