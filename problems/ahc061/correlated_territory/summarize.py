#!/usr/bin/env python3
import csv,statistics as st,sys
from pathlib import Path
expected={'dev':(12,8),'dev-budget':(12,5),'holdout':(24,4),'bare':(8,2),'alternate':(8,2),'distributed':(50,2)}
pairs={'dev':[('old','clone'),('old','one'),('one','plain'),('plain','geo'),('geo','geo_low'),('geo','geo_high'),('geo_high','larger'),('old','larger')],
       'dev-budget':[('one750','deep750'),('deep750','collide750'),('deep750','fixed'),('collide750','fast_fixed'),('fixed','fast_fixed')],
       'holdout':[('old','candidate'),('one750','candidate'),('fixed','candidate')],
       'bare':[('old','candidate')], 'alternate':[('candidate','alternate')], 'distributed':[('old','candidate')]}
def report(p,arms):
    r=list(csv.DictReader(p.open()))
    m={(x['arm'],int(x['seed'])):x for x in r}
    ids=sorted({int(x['seed']) for x in r});names=sorted({x['arm'] for x in r})
    assert len(r)==len(ids)*len(names)==len(m) and r
    if p.stem in expected:assert (len(ids),len(names))==expected[p.stem]
    print(p.stem)
    one=set()
    for i in ids:
        assert len({m[a,i]['input_sha256'] for a in names})==1
        one.add(m[names[0],i]['input_sha256'])
    assert len(one)==len(ids)
    ab={}
    for n in names:
        rows=ab[n]=arms[p.stem,n]=[m[n,i] for i in ids]
        time=[float(x['wall_ms']) for x in rows]
        assert max(time)<2000
        print(f" {n}: n={len(rows)} pts={sum(int(x['score']) for x in rows)} median_ms={st.median(time):.3f} max_ms={max(time):.3f}")
    for old,new in pairs.get(p.stem,[]):
        d=[int(y['score'])-int(x['score']) for x,y in zip(ab[old],ab[new])]
        if old=='old' and new=='clone':assert all(x['moves']==y['moves'] for x,y in zip(ab[old],ab[new]))
        print(f" {old}->{new}: delta={sum(d):+d} ({sum(d)/sum(int(x['score']) for x in ab[old]):+.4%}) "
              f"{sum(v>0 for v in d)}W/{d.count(0)}T/{sum(v<0 for v in d)}L median={st.median(d):+g} "
              f"worst={min(d):+d}@{ids[d.index(min(d))]} best={max(d):+d}@{ids[d.index(max(d))]}")
    return one,len(r),max(float(x['wall_ms']) for x in r)
if __name__=='__main__':
    arms={};hashes=set();total=0;wall=0
    for arg in sys.argv[1:]:
        h,n,m=report(Path(arg),arms);hashes|=h;total+=n;wall=max(wall,m)
    if ('dev','larger') in arms and ('dev-budget','fixed') in arms:
        a,b=arms['dev','larger'],arms['dev-budget','fixed']
        assert all(x['seed']==y['seed'] and x['moves']==y['moves'] for x,y in zip(a,b))
        print(f"kernel same traces {len(a)}; full-process speed={sum(float(x['wall_ms']) for x in a)/sum(float(x['wall_ms']) for x in b):.4f}x.")
    print(f"verified={total} distinct={len(hashes)} max_ms={wall}")
