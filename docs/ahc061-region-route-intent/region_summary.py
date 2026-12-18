from pathlib import Path
import collections,csv,gzip,statistics,sys,re,json
root=Path(sys.argv[1]);g=collections.defaultdict(dict);src={}
for p in sorted(root.glob('region-*/cases.csv')):
    for r in csv.DictReader(p.open()):
        assert r['arm'] not in g[r['file']]
        g[r['file']][r['arm']]=r;src[r['file']]=p.parent
assert len(g)==12 and all(set(r)=={'old','strong','more','shadow','route'} for r in g.values())
out={}
for arm in ('old','strong','more','shadow','route'):
    vals=[c[arm] for c in g.values()]
    d=[int(c[arm]['score'])-int(c['strong']['score']) for c in g.values()]
    z=[list(map(int,r['diag'].split(';')[1].split())) for r in vals if ';'in r['diag'] and r['diag'].split(';')[1]]
    out[arm]=dict(score=sum(int(r['score'])for r in vals),difference=sum(d),excluding_best=sum(d)-max(0,max(d)),
        wtl=[sum((s>0)-(s<0)==k for s in d)for k in (1,0,-1)],max_time=max(float(r['wall'])for r in vals),median_time=statistics.median(float(r['wall'])for r in vals),
        dialogue_matches=sum(c[arm]['moves']==c['strong']['moves']for c in g.values()),totals=list(map(sum,zip(*z)))if z else [])
features=[]
for f,c in g.items():
    m={}
    for a in ('strong','shadow','route'):
        raw=gzip.decompress((src[f]/(f+'-'+a+'-0.log.gz')).read_bytes())
        m[a]=[list(map(int,x.split()))for x in re.findall(rb'^Turn (.+)$',raw,re.M)]
        assert len(m[a])==100
    dt=next((i for i,(x,y) in enumerate(zip(m['strong'],m['route']))if x!=y),-1)
    if dt>=0: assert m['strong'][dt][0]!=m['route'][dt][0] and m['strong'][dt][1:]==m['route'][dt][1:]
    ds=next((i for i,(x,y) in enumerate(zip(m['strong'],m['shadow']))if x!=y),-1)
    features.append(dict(file=f,M=int(c['strong']['M']),U=int(c['strong']['U']),
           first_route_divergence=dt, first_shadow_divergence=ds, score_difference=int(c['route']['score'])-int(c['strong']['score'])))
print(json.dumps(dict(arms=out,cases=features),indent=2))
