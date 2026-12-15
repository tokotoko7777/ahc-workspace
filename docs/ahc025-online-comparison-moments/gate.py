#!/usr/bin/env python3
import csv,json,sys,statistics
from pathlib import Path
def study(path):
    rows=list(csv.DictReader(open(path)))
    z={a:{r['file']:r for r in rows if r['arm']==a} for a in ['old','more','model']}
    assert len(z['model']) in (96,36) and all(z['model'].keys()==x.keys() for x in z.values())
    hi=[i for i,r in z['old'].items() if 10*int(r['N'])<=int(r['Q'])]
    lo=z['old'].keys()-set(hi)
    assert all(len({v[i]['output_sha256'] for v in z.values()})==1 for i in lo)
    assert len({r['seed'] for r in z['old'].values()})==len(z['old'])
    result={}
    for k,g in [('all',list(z['old'])),('high',hi),('high-D2',[i for i in hi if int(z['old'][i]['D'])==2]),
                ('high-many',[i for i in hi if int(z['old'][i]['D'])>=12]),('low-mid',sorted(lo))]:
        arms={}
        if not g:continue
        for a,v in z.items():
            score=[int(v[i]['score']) for i in g]
            t=[float(v[i]['seconds']) for i in g];assert max(t)<2.
            arms[a]=dict(absolute=sum(score),max_s=max(t),med_s=statistics.median(t))
            if k=='all':
                s=[float(r['strict_seconds']) for r in v.values() if r['strict_seconds']]
                if s:arms[a].update(max_independent_s=max(s))
        for a in ['old','more']:
            delta=[int(z['model'][i]['score'])-int(z[a][i]['score']) for i in g]
            arms['model'].update({f'W_T_L_vs_{a}':[sum(s<0 for s in delta),sum(s==0 for s in delta),sum(s>0 for s in delta)]})
            r0=max(g,key=lambda i:int(z['model'][i]['score'])-int(z[a][i]['score']))
            arms['model'][f'max_loss_vs_{a}']=[max(delta),r0,z[a][r0]['score'],z['model'][r0]['score']]
        result[k]=dict(n=len(g),arms=arms)
    return result
held=study(sys.argv[1]);stress=study(sys.argv[2])
def b(z,k,a):return z[k]['arms'][a]['absolute']
def eff(z,k,a):
    return b(z,k,'model')/b(z,k,a)
assert all(eff(held,'high',a)<.85 for a in ['old','more'])
w,t,l=held['high']['arms']['model']['W_T_L_vs_more'];assert w>l
assert all(eff(stress,'high',a)<=1 for a in ['old','more'])
assert eff(held,'high-D2','old')<=1 and eff(held,'high-many','old')<=1
assert max(z['high']['arms']['model']['max_loss_vs_old'][0] for z in (held,stress))<=800000
print(json.dumps(dict(held=held,stress=stress,passed=True),indent=2))
