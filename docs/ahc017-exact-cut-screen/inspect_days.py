#!/usr/bin/env python3
"""Post-freeze diagnosis only: in the largest gain and loss, check day contributions."""
from pathlib import Path
import csv,subprocess,json,sys
p=Path(__file__).resolve().parent
root=Path(sys.argv[1]).resolve()
bin=Path(sys.argv[2]).resolve()
def data():
    for s in ('holdout','stress'):
        d={}
        for r in csv.DictReader((p/(s+'.csv')).open()):d.setdefault(r['file'],{})[r['arm']]=r
        for k,z in d.items():
            if 'old' in z and 'selected' in z:
                yield (int(z['selected']['score'])-int(z['old']['score']),s,k,z)
rows=sorted(data(),key=lambda x:x[0])
assert len(rows)==24
out=[]
for d,s,k,z in (rows[0],rows[-1]):
    v=[]
    for arm in ('old','selected'):
        f=root/s/'in'/(k+'.txt')
        o=root/s/f'{k}.{arm}.0.out'
        run=subprocess.run([bin,f,o],capture_output=True,check=True,text=True)
        assert list(map(int,run.stdout.split()))==[int(z[arm]['score']),0]
        day=dict((int(a),int(b)) for a,b in [r.split() for r in run.stderr.splitlines()])
        assert len(day)==int(z[arm]['D'])
        v.append(day)
    impacts=[(i,v[1][i]-v[0][i]) for i in v[0]]
    before,after=(sum(w.values()) for w in v)
    n=int(z['old']['N']);den=n*(n-1)//2*len(v[0])
    formula=lambda a:(2000*a+den)//(2*den)
    assert formula(after)-formula(before)==d
    out.append(dict(cohort=s,file=k,seed=z['old']['seed'],delta=d,days=len(v[0]),days_with_gain=sum(x[1]<0 for x in impacts),
       maximum_day_gain=min(impacts,key=lambda x:x[1]),maximum_day_loss=max(impacts,key=lambda x:x[1]),
       day_weight_increase=impacts))
(p/'day_diagnostics.json').write_text(json.dumps(out,indent=2)+'\n')
