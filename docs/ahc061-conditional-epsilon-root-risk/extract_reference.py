import csv,sys
from pathlib import Path
a,b=map(Path,sys.argv[1:])
b.mkdir(parents=True,exist_ok=True)
named={'inc':'incumbent','fin':('control','prefix','adaptive'),'stat':'static'}
p=sorted(a.glob('cases-*.csv'))
assert p
seen=set()
for j,f in enumerate(p):
    rows=list(csv.DictReader(f.open()))
    for r in rows:
        assert r['case'] not in seen
        seen.add(r['case'])
    for prefix,arms in named.items():
        if isinstance(arms,str):arms=(arms,)
        with (b/f'{prefix}-{j:03d}.csv').open('w') as q:
            w=csv.writer(q,lineterminator='\n');w.writerow('case seed M U arm score wall moves input_sha diag'.split())
            for r in rows:
                for k in arms:w.writerow([r['case'],r['seed'],r['M'],r['U'],k,r[k],r[k+'_s'],r[k+'_trace_sha'],r['input_sha'],''])
assert len(seen)==3000
