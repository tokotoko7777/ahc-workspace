#!/usr/bin/env python3
import csv,hashlib,json,math,statistics
from pathlib import Path
p=Path(__file__).resolve().parent
def sha(x):return hashlib.sha256(x.read_bytes()).hexdigest()
def load(name,count):
    manifest=json.loads((p/'run'/name/'manifest.json').read_text())
    filehash={x['file']:x['input_sha'] for x in manifest}
    assert len(filehash)==count
    result={d:{} for d in ('old14','hard','dense6','shadow')}
    for x in csv.DictReader((p/'results'/f'{name}.csv').open()):
        assert x['input_sha']==filehash[x['file']]
        k=result[x['arm']]
        assert x['file'] not in k
        k[x['file']]=x
    for a,rows in result.items():
        assert set(rows)==set(filehash)
        for f,x in rows.items():
            assert x['score'].isdigit() and int(x['score'])>0
            out=p/'run'/name/f'{f}.{a}.{name}.out'
            assert out.is_file() and sha(out)==x['out_sha']
    return result
a,b=load('frozenholdout',48),load('frozenstress',24)
deadline=max(float(r['wall']) for z in (a,b) for rows in z.values() for r in rows.values())
valid=all(int(r['disconnected'])==0 for z in (a,b) for rows in z.values() for r in rows.values())
def compare(z,r):
    diff=[]
    for i,x in z['dense6'].items():
        old=int(z[r][i]['score']);new=int(x['score'])
        diff.append((i,old,new,int(x['D']),int(x['M']),int(x['K'])))
    def k(rows):
        od=sum(x[1] for x in rows);nw=sum(x[2] for x in rows)
        win=sum(x[2]<x[1] for x in rows);tie=sum(x[2]==x[1] for x in rows)
        delta=[x[2]-x[1] for x in rows]
        best=min(delta);worst=max(rows,key=lambda x:x[2]/x[1])
        return dict(old=od,new=nw,delta=nw-od,n=len(rows),wtl=[win,tie,len(rows)-win-tie],
            geo_ratio=math.exp(statistics.mean(math.log(x[2]/x[1]) for x in rows)),
            without_max_gain=nw-od-min(0,best),worst=[worst[0],worst[1],worst[2],(worst[2]/worst[1]-1)*100],
            exact_ge_0p20Improvement=(nw-od)*500<=-od,wins_majority=2*win>len(rows),
            at_most_2pct_regression=all(x[2]*100<=x[1]*102 for x in rows),
            at_most_0p2pct_total_regression=(nw-od)*500<=od)
    return dict(all=k(diff),bands={name:k([x for x in diff if l<=x[3]<=h]) for name,l,h in
        [('D5-13',5,13),('D14-22',14,22),('D23-30',23,30)]})
out=dict(cases=72,rows=288,valid=valid,wall_max=deadline,
         natural={q:compare(a,q) for q in ('old14','hard','shadow')},
         tight={q:compare(b,q) for q in ('old14','hard','shadow')},
         verify='all CSV rows require official and independent agreement in bench_resume')
checks={}
for r in ('old14','shadow'):
    t=out['natural'][r]['all']
    checks[r]=[t['exact_ge_0p20Improvement'],t['without_max_gain']<0,t['wins_majority'],t['at_most_2pct_regression']]
out['natural_checks']={k:dict(zip(['delta','trim','win','max'],v,strict=True)) for k,v in checks.items()}
out['tight_check']=out['tight']['old14']['all']['at_most_0p2pct_total_regression']
out['pass']=valid and deadline<=4.2 and out['tight_check'] and all(all(v) for v in checks.values())
(p/'results'/'GATE_RESULT.json').write_text(json.dumps(out,indent=2)+'\n')
print(json.dumps(out,indent=2))
