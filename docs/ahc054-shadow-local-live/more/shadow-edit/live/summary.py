import csv,json,statistics,sys
from pathlib import Path
p=Path(sys.argv[1])
raw={}
for w,d in [('A','shadow-live-A'),('E','shadow-live-E')]:
    g={}
    rr=list(csv.DictReader((p/d/'compare.csv').open()))
    for r in rr:
        g.setdefault(r['idx'],{})[r['arm']]=r
    assert len(g)==6
    assert all(set(x)=={'old','shadow','leaf','old_extra','candidate'} for x in g.values())
    raw[w]=list(g.values())
out={}
def score(t,a):return int(t[a]['score'])
controls=('shadow','leaf','old_extra','old')
for k,b in raw.items():
    rows={}
    for a in ('candidate',*controls):
        s=[score(x,a) for x in b];times=[float(v[a]['wall_s'])for v in b]
        rows[a]={'score':sum(s),'max_s':max(times),'median_s':statistics.median(times),
                 'median_sim':statistics.median(int(float(v[a]['sim_calls']))for v in b)}
    comp={}
    for a in controls:
        old=[score(x,a)for x in b];new=[score(x,'candidate')for x in b]
        delta=[u-v for u,v in zip(new,old,strict=True)]
        comp[a]={'relative_pct':(sum(new)/sum(old)-1)*100,
                 'w_t_l':[(sum((d>0)-(d<0)==j for d in delta))for j in (1,0,-1)],
                 'gain':sum(delta),'without_best':sum(delta)-max(delta),
                 'worst_loss':min(delta),'worst_pct':(min(x/y for x,y in zip(new,old,strict=True))-1)*100,
                 'severe':sum(o-n>max(300,52*o/100)for n,o in zip(new,old,strict=True))}
    out[k]={'arms':rows,'pair':comp}
out['gate']={
    'natural_at_least_3':all(out['A']['pair'][a]['relative_pct']>=3.0 for a in ('leaf','old_extra')),
    'stress_nonnegative':all(out['E']['pair'][a]['relative_pct']>=0 for a in ('leaf','old_extra')),
    'broad_without_one':all(out[b]['pair'][a]['without_best']>0 for b in ('A','E') for a in ('leaf','old_extra')),
    'no_severe':all(out[b]['pair'][a]['severe']==0 for b in ('A','E')for a in controls),
    'all_timely':all(out[b]['arms'][a]['max_s']<1.85 for b in ('A','E')for a in ('candidate',*controls)),
}
out['gate']['all']=all(out['gate'].values())
print(json.dumps(out,indent=2))
