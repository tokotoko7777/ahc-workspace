#!/usr/bin/env python3
"""Readback-only: raw output SHA/official score, schedule and Decimal log bootstrap."""
import csv,hashlib,itertools,json,math,random,re,sys
from decimal import Decimal,localcontext
from pathlib import Path
d,plan,old=map(Path,sys.argv[1:])
s=list(csv.DictReader((d/'scores.csv').open()))
p=list(csv.DictReader((plan/'schedule.csv').open()))
old_rows=list(csv.DictReader((old/'guard_diffs.csv').open()))
assert len(s)==len(p)==288 and len(old_rows)==16
meta=json.loads((d/'summary.json').read_text())
extract=meta['new_v3_guard_only']; labels={}; raw_wall=0.
for a,b in zip(s,p,strict=True):
    for k in ('group','case','trial','mode','index','position','seed','K','T','D','in_sha','work'):assert a[k]==b[k]
    stem=b['artifact_stem']
    x=(d/'raw'/f'{stem}.out').read_bytes()
    h=hashlib.sha256(x).hexdigest()
    assert h==a['out_sha']
    sc=int(re.fullmatch(rb'Score = (\d+)\s*',(d/'raw'/f'{stem}.judge').read_bytes())[1])
    assert sc==int(a['score'])
    body=x.splitlines()[39:]
    assert len(body)==int(a['ops'])<=int(a['T'])
    assert sum(z.startswith(b'1 ') for z in body)==int(a['pours'])
    assert sum(z.startswith(b'2 ') for z in body)==1000
    r=labels.setdefault(a['case'],{})
    r[a['mode']]=(sc,int(a['position']),h,int(a['index']),a['group'])
    raw_wall=max(raw_wall,float(a['wall_s']))
assert raw_wall==extract['max_wall']
groups=('short','edge','kshort','klong')
def logrow(r):
    v=[Decimal(x).ln() for x in r]
    a,b,c,d=v
    return float((c+d-a-b)/Decimal(2)),float(abs(c-d)-abs(a-b)),float(max(c,d)-max(a,b))
v2={g:[] for g in groups};v3={g:[] for g in groups}
with localcontext() as c:
    c.prec=38
    for r in old_rows:
        v2[r['group']].append(logrow([int(r[a]) for a in ('A1','A2','D1','D2')]))
    for g in groups:
        cases=sorted([r for r in labels.values() if r['A1'][4].endswith('-'+g)],key=lambda r:r['A1'][3])
        assert len(cases)==12
        for a,b in itertools.combinations(('A1','A2','D1','D2'),2):
            assert sum(r[a][1]<r[b][1] for r in cases)==6
        for r in cases:
            assert r['FA'][0]==r['FD'][0] and r['FA'][2]==r['FD'][2]
            v3[g].append(logrow([r[a][0] for a in ('A1','A2','D1','D2')]))
def bootstrap(data):
    n=len(data[groups[0]]);assert [len(data[g]) for g in groups]==[n]*4
    rng=random.Random(660482019)
    b0=[];b1=[]
    for k in range(20000):
        r=[x[rng.randrange(n)] for x in data.values() for _ in range(n)]
        b0.append(math.fsum(z[0] for z in r)/(4*n))
        b1.append(math.fsum(z[1] for z in r)/(4*n))
    b0.sort();b1.sort()
    return dict(n=4*n,mean_upper95=b0[18999],dispersion_upper95=b1[18999],tail=max(r[2] for x in data.values() for r in x))
tab={}
for name,m in (('new_v3_guard_only',v3),('old_v2_guard_only',v2),('combined_v2_v3_guard_reference',{g:v2[g]+v3[g] for g in groups})):
    q=bootstrap(m);a=meta[name]
    assert abs(q['mean_upper95']-a['guard_mean']['upper95'])<2e-14
    assert abs(q['dispersion_upper95']-a['guard_dispersion']['upper95'])<2e-14
    assert abs(q['tail']-a['guard_max_tail'])<2e-14
    tab[name]=q
print(json.dumps(dict(output_count=288,case_count=len(labels),schedule_exact=True,
        live_pairwise_order_balanced_in_each_layer=True,raw_clock_max=raw_wall,verified_rust_output_count=288,
        fixed_exact_pairs=48,readback_statistics=tab),sort_keys=True,indent=2))
