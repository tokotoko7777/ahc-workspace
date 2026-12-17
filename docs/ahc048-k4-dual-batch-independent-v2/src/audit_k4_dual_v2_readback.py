#!/usr/bin/env python3
"""Readback only; this script cannot change the prepared acceptance gate."""
import csv,hashlib,itertools,json,math,random,re,statistics,sys
from decimal import Decimal,localcontext
from pathlib import Path
d=Path(sys.argv[1])
exp=json.loads((d/'summary.json').read_text())
s=list(csv.DictReader((d/'scores.csv').open()));assert len(s)==len({(r['case'],r['trial'],r['mode']) for r in s})==216
tab={};T=0.
for r in s:
    stem=f"{r['case']}.{r['trial']}.{r['mode']}"
    out=(d/'raw'/f'{stem}.out').read_bytes()
    assert hashlib.sha256(out).hexdigest()==r['out_sha']
    score=int(re.fullmatch(rb'Score = (\d+)\s*',(d/'raw'/f'{stem}.judge').read_bytes())[1])
    assert score==int(r['score'])
    body=out.splitlines()[39:]
    assert len(body)==int(r['ops'])<=int(r['T'])
    assert sum(x.startswith(b'1 ') for x in body)==int(r['pours'])
    assert sum(x.startswith(b'2 ') for x in body)==1000
    r['score']=score
    for name in ('wall_s','cpu_s'):r[name]=float(r[name])
    for name in ('position','index'):r[name]=int(r[name])
    T=max(T,r['wall_s'])
    tab.setdefault(r['case'],{})[r['mode']]=r
assert len(tab)==56 and T==exp['max_wall']
for a,b,cap in [
    ('A','B',('nat','boundary','expensive')),
    ('A','D',('nat','boundary','expensive')),
    ('B','D',('nat','boundary','expensive')),
    *((a,b,('short','edge','kshort','klong')) for a,b in itertools.combinations(('A1','A2','D1','D2'),2)),
]:
    for key in cap:
        sample=[x for x in tab.values() if a in x and x[a]['group'].endswith('-'+key)]
        assert sum(x[a]['position']<x[b]['position'] for x in sample)*2==len(sample)
st=('short','edge','kshort','klong');layer={}
with localcontext() as w:
    w.prec=38
    for g in st:
        x=sorted([z for z in tab.values() if 'A1'in z and z['A1']['group'].endswith('-'+g)],key=lambda item:item['A1']['index'])
        assert len(x)==4
        layer[g]=[]
        for row in x:
            r=[Decimal(row[a]['score']).ln() for a in ('A1','A2','D1','D2')]
            a,b,c,d0=r
            v=float((c+d0-a-b)/Decimal(2))
            k=float(abs(c-d0)-abs(a-b))
            t=float(max(c,d0)-max(a,b))
            layer[g].append((v,k,t))
randomness=random.Random(660482019)
aa=[];bb=[]
for k in range(20000):
    q=[x[randomness.randrange(4)] for x in layer.values() for __ in range(4)]
    aa.append(math.fsum(t[0] for t in q)/16)
    bb.append(math.fsum(t[1] for t in q)/16)
aa.sort();bb.sort()
a95=aa[18999];b95=bb[18999];tail=max(z[2] for x in layer.values() for z in x)
assert abs(a95-exp['guard_mean']['upper95'])<2e-14
assert abs(b95-exp['guard_dispersion']['upper95'])<2e-14
assert abs(tail-exp['guard_max_tail'])<2e-14
bytype={kind:sum(r['trial']==kind for r in s) for kind in ('positive','negative','fixed')}
print(json.dumps(dict(checked_output_sha_and_score=len(s),checks_of_order='pairwise exactly balanced in each live layer',
    controls=bytype,guard_audit=dict(mean_upper95=a95,width_upper95=b95,max_tail=tail),
    exact_Rust_scores_verified_by_reopening_saved_judges=True),indent=2))
