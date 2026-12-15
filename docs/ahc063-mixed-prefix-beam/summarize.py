#!/usr/bin/env python3
import csv,statistics as st,sys
from pathlib import Path
expected={'dev':(12,6),'dev2':(12,4),'dev3':(12,5),'holdout':(24,5),'alternate':(8,2),'bare':(8,2),'distributed':(50,2)}
pairs={'dev':[('old','clone'),('old','equal'),('equal','direction'),('direction','bite'),('equal','bite')],
       'dev2':[('equal','errors'),('errors','suffix'),('suffix','divers'),('equal','divers')],
       'dev3':[('old','equal'),('equal','mixed'),('mixed','divers'),('divers','mend')],
       'holdout':[('old','candidate'),('equal','candidate'),('mixed','candidate'),('candidate','mend')],
       'alternate':[('candidate','other_rng')],'bare':[('old','candidate')],'distributed':[('old','candidate')]}
def run(fs):
    h={};total=maxus=0
    for f in fs:
        rows=list(csv.DictReader(f.open()));s=f.stem
        ids=sorted({int(x['seed']) for x in rows});arms=sorted({x['arm'] for x in rows})
        if s in expected:assert (len(ids),len(arms))==expected[s]
        x={(r['arm'],int(r['seed'])):r for r in rows};assert len(rows)==len(x)==len(ids)*len(arms)
        print(s)
        for r in rows:
            seed=int(r['seed'])
            assert h.setdefault(seed,r['input_sha256'])==r['input_sha256']
            assert int(r['elapsed_us'])<2000000
            if r.get('errors') is not None:
                assert int(r['cost'])==int(r['moves'])+10000*(int(r['errors'])+2*int(r['missing']))
        for k in ids:
            assert len({x[a,k]['warm'] for a in arms if x[a,k].get('warm')})<=1
            if 'old' in arms and 'clone' in arms:assert x['old',k]['output_sha256']==x['clone',k]['output_sha256']
        for a in arms:
            d=[x[a,k] for k in ids]
            add=lambda k:sum(int(r.get(k) or 0) for r in d)
            t=[int(r['elapsed_us'])/1000 for r in d]
            perfect=sum(r['perfect']=='True' for r in d)
            print(a,'n',len(ids),'cost',add('cost'),'perfect',perfect,'moves',add('moves'),'bites',add('bites'),
                  'errors',add('errors') if 'errors' in d[0] else 'NA','missing',add('missing') if 'missing' in d[0] else 'NA',
                  f'median_ms {st.median(t):.3f} max_ms {max(t):.3f}',
                  'repairs',add('repairs'),'escaped',add('escaped'),'mend_attempts',add('recoveries'),'mend_found',add('recovered'))
        for a,b in pairs.get(s,[]):
            v=[int(x[a,k]['cost'])-int(x[b,k]['cost']) for k in ids]
            print(f" {a} -> {b}: saving={sum(v):+d} ({sum(v)/sum(int(x[a,k]['cost']) for k in ids):+.3%}), "
                  f"{sum(y>0 for y in v)}W/{v.count(0)}T/{sum(y<0 for y in v)}L, median={st.median(v):+g}, "
                  f"worst={min(v):+d}@{ids[v.index(min(v))]}, best={max(v):+d}@{ids[v.index(max(v))]}")
        total+=len(rows);maxus=max(maxus,max(int(r['elapsed_us'])for r in rows))
    assert len(h)==len(set(h.values()))
    print('verified',total,'distinct',len(h),'max_ms',maxus/1000)
if __name__=='__main__':run([Path(x)for x in sys.argv[1:]])
