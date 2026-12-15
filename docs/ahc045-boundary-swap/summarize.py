import argparse,csv,collections,json,statistics
p=argparse.ArgumentParser();p.add_argument('base');p.add_argument('files',nargs='+')
p.add_argument('--split',action='store_true')
a=p.parse_args()
index=collections.defaultdict(dict)
for f in a.files:
    for r in csv.DictReader(open(f)):
        key=(r['file'],r['seed'],r['input_sha'])
        assert r['arm'] not in index[key]
        index[key][r['arm']]=r
first=next(iter(index.values()))
assert all(x.keys()==first.keys() for x in index.values())
def summarize(rows):
    out={}
    for name in first:
        r=[x[name] for x in rows]
        d=[int(x[name]['score'])-int(x[a.base]['score']) for x in rows]
        times=[float(q['wall']) for q in r]
        qs=[int(q['queries']) for q in r]
        rel=[v/int(q[a.base]['score']) for v,q in zip(d,rows,strict=True)]
        diags=[list(map(float,q['diag'].split('MULTICUT ')[1].split(';')[0].split()))
               for q in r if 'MULTICUT ' in q['diag']]
        out[name]={'cases':len(r),'score':sum(int(q['score']) for q in r),'delta':sum(d),'queries':sum(qs),
                   'wtl':[sum(v<0 for v in d),sum(v==0 for v in d),sum(v>0 for v in d)],
                   'worst_delta':max(d),'max_degradation_pct':100*max(rel),
                   'max_queries':max(qs),'median_wall':statistics.median(times),'max_wall':max(times),
                   'diag_count':len(diags),'diag_sum':[sum(x) for x in zip(*diags)]}
    return out
rows=list(index.values())
s={'overall':summarize(rows)}
if a.split:
    rows.sort(key=lambda r:int(r[a.base]['m']))
    b=len(rows)//3
    for i,(l,h) in enumerate(((0,b),(b,2*b),(2*b,len(rows)))):
        s[f'g{i}']={'M_range':[rows[l][a.base]['m'],rows[h-1][a.base]['m']],
                     'stats':summarize(rows[l:h])}
print(json.dumps(s,indent=2))
