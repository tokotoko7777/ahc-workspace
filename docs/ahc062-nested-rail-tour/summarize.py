#!/usr/bin/env python3
import csv,statistics as st,sys
from pathlib import Path
pairs={'dev':[('old','clone'),('two','four'),('four','five'),('five','eight'),('five','ten'),('two','buffer'),('five','combo')],
       'dev2':[('clone','filter'),('two_fast','five_clean'),('five_clean','five_3opt')],
       'holdout':[('old','candidate'),('old_equal','candidate'),('five_clean','candidate')],
       'bare':[('old','candidate')],'distributed':[('old','candidate')]}
counts={'dev':(10,9),'dev2':(8,5),'dev3':(4,2),'holdout':(20,4),'bare':(8,2),'distributed':(50,2)}
def run(files):
    n=0;hashes={};maxus=0
    for f in files:
        name=f.stem;rows=list(csv.DictReader(f.open()))
        ids=sorted({int(r['seed']) for r in rows});arms=sorted({r['arm'] for r in rows})
        if name in counts:assert (len(ids),len(arms))==counts[name],(name,len(ids),len(arms))
        by={(r['arm'],int(r['seed'])):r for r in rows};assert rows and len(rows)==len(ids)*len(arms)==len(by)
        print(name)
        for r in rows:
            assert int(r['score'])==(int(r['raw'])+20000)//40000
            assert int(r['elapsed_us'])<3000000
            assert hashes.setdefault(int(r['seed']),r['input_sha256'])==r['input_sha256']
            maxus=max(maxus,int(r['elapsed_us']))
        for a in arms:
            ra=[by[a,s] for s in ids]
            collect=lambda k:sum(int(x.get(k) or 0) for x in ra)
            sec=[int(x['elapsed_us'])/1000 for x in ra]
            initial=sum((int(x['init'])+20000)//40000 for x in ra)
            print(f" {a}: n={len(ra)}, official={collect('score')}, initial={initial}, "
                  f"median_ms={st.median(sec):.3f}, max_ms={max(sec):.3f}, "
                  f"trial={collect('trials')}, trial3={collect('trials3')}, final3={collect('moves3')}")
        for a,b in pairs.get(name,[]):
            x=[by[a,s] for s in ids];y=[by[b,s] for s in ids]
            d=[int(b['score'])-int(a['score']) for a,b in zip(x,y)]
            if (a,b) in [('old','clone'),('clone','filter')]:
                assert all(a['output_sha256']==b['output_sha256'] for a,b in zip(x,y))
                print(' identical work:',len(x),'speed',sum(int(a['elapsed_us']) for a in x)/sum(int(b['elapsed_us']) for b in y))
            if a=='five_clean':assert all(a['init']==b['init'] and a['flags']==b['flags'] for a,b in zip(x,y))
            print(f" {a}->{b}: delta={sum(d):+d} ({sum(d)/sum(int(r['score']) for r in x):+.5%}), "
                  f"{sum(i>0 for i in d)}W/{d.count(0)}T/{sum(i<0 for i in d)}L, median={st.median(d):+g}, "
                  f"worst={min(d):+d}@{ids[d.index(min(d))]}, best={max(d):+d}@{ids[d.index(max(d))]}")
        n+=len(rows)
    assert len(hashes)==len(set(hashes.values()))
    print(f'verified={n}, distinct={len(hashes)}, max_ms={maxus/1000:.3f}')
if __name__=='__main__':run([Path(a) for a in sys.argv[1:]])
