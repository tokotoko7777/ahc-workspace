import argparse,csv,collections,json,statistics
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('base');p.add_argument('file',nargs='+')
p.add_argument('--by-length',action='store_true')
a=p.parse_args()
d=collections.defaultdict(dict)
for f in a.file:
    for r in csv.DictReader(open(f)):
        k=r['case'];arm=r['arm']
        assert arm not in d[k],(f,k,arm)
        if d[k]:
            same=next(iter(d[k].values()))
            assert (r['seed'],r['input_sha'],r['x'])==(same['seed'],same['input_sha'],same['x'])
        d[k][arm]=r
keys=next(iter(d.values())).keys()
assert all(r.keys()==keys for r in d.values())
def summarize(rows):
    result={}
    for arm in keys:
        rs=[r[arm] for r in rows]
        ds=[int(r[arm]['score'])-int(r[a.base]['score']) for r in rows]
        ts=[float(r['wall']) for r in rs]
        result[arm]={
            'cases':len(rs),'scores':sum(int(r['score']) for r in rs),'delta':sum(ds),
            'wtl':[sum(q<0 for q in ds),sum(q==0 for q in ds),sum(q>0 for q in ds)],
            'worst_delta':max(ds),'best_delta':min(ds),
            'C':sum(int(r['c']) for r in rs),'Q':sum(int(r['q']) for r in rs),'rules':sum(int(r['rules']) for r in rs),
            'moves_extra':sum(int(r['moves'])-int(r['x']) for r in rs),
            'median_wall':statistics.median(ts),'max_wall':max(ts)}
    return result
z={'overall':summarize(list(d.values()))}
if a.by_length:
    r=sorted(d.values(),key=lambda x:int(x[a.base]['x']));n=len(r)
    z['by_length']=[]
    for l,h in [(0,n//3),(n//3,2*n//3),(2*n//3,n)]:
        z['by_length'].append({'range_X':[int(r[l][a.base]['x']),int(r[h-1][a.base]['x'])],
                               'details':summarize(r[l:h])})
print(json.dumps(z,indent=2))
