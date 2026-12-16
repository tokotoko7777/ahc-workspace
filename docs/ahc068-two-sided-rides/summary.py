from pathlib import Path
import argparse,csv,json
p=argparse.ArgumentParser()
p.add_argument('csv',type=Path,nargs='+');p.add_argument('--old',default='old');p.add_argument('--out',type=Path)
a=p.parse_args()
def summary(rows,old,new):
    extra={}
    for r in rows.values():
        for k,v in r[new]['metrics'].split() and (x.split('=',1) for x in r[new]['metrics'].split()):
            extra[k]=extra.get(k,0)+int(v)
    x=[v[old] for v in rows.values()];y=[v[new] for v in rows.values()]
    assert all(r['input_sha']==s['input_sha'] for r,s in zip(x,y))
    dx=[int(u['turns'])-int(v['turns']) for u,v in zip(x,y)]
    ds=[int(v['score'])-int(u['score']) for u,v in zip(x,y)]
    return dict(n=len(x),turns=[sum(int(q['turns']) for q in r) for r in (x,y)],scores=[sum(int(q['score']) for q in r) for r in (x,y)],
       gained=sum(ds),net_fewer=sum(dx),wtl=[sum(d>0 for d in ds),ds.count(0),sum(d<0 for d in ds)],
       without_largest=sum(ds)-max(0,max(ds)),worst_score_drop=min(ds),best_score_gain=max(ds),worst_more_turns=-min(dx),
       max_s=max(float(v['wall_s']) for v in y),
       cpu=[sum(float(q['cpu_s']) for q in r) for r in (x,y)],wall=[sum(float(q['wall_s']) for q in r) for r in (x,y)],
       identical=sum(r['output_sha']==s['output_sha'] for r,s in zip(x,y)),metrics=extra)
result={}
for f in a.csv:
    grouped={};r=list(csv.DictReader(f.open()))
    assert r and a.old in {x['arm'] for x in r}
    for x in r:
        k=(x['file'],x['rep']);g=grouped.setdefault(k,{})
        assert x['arm'] not in g;g[x['arm']]=x
    same=sorted(next(iter(grouped.values())))
    assert all(sorted(v)==same for v in grouped.values())
    result[f.stem]={k:dict(overall=summary(grouped,a.old,k),
          wall_density={str(b):summary({x:r for x,r in grouped.items() if int(r[k]['bucket'])==b},a.old,k)
             for b in sorted({int(r[k]['bucket']) for r in grouped.values()})})
          for k in same if k!=a.old}
s=json.dumps(result,indent=2)+'\n'
if a.out:a.out.write_text(s)
else:print(s,end='')
