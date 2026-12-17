import argparse,csv,json,statistics
from collections import Counter
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('new',type=Path);p.add_argument('old',type=Path)
a=p.parse_args()
def read(d):
    out={}
    for f in sorted(d.glob('cases-*.csv')):
        for r in csv.DictReader(f.open()):
            assert r['file'] not in out
            out[r['file']]=r
    assert len(out)==3000
    return out
A,B=read(a.old),read(a.new)
assert A.keys()==B.keys()
def inspect(rows):
    c=Counter();rel=[];deltas=[]
    for r in rows:
        x,y=int(r['incumbent']),int(r['candidate']);c.update(n=1,old=x,new=y,reuse=int(r['reuse_actions']),certificate=int(r['cut_gain']))
        c['wins' if y<x else 'ties' if y==x else 'losses']+=1
        c['over3pct_losses']+=100*(y-x)>3*x
        c['relative_delta']+=int(r['candidate_points'])-int(r['incumbent_points'])
        c['incumbent_state_delta_raw']+=y+int(r['cut_gain'])-x
        rel.append((y/x-1)*100);deltas.append(y-x)
    if c['n']:
        c.update(delta=c['new']-c['old'])
    return dict(**c,median_relative_pct=statistics.median(rel) if rel else None,
                sum_pct=(100*c['delta']/c['old']) if c['n'] else None)
details=[];same_q=[]
for key,r in B.items():
    old=A[key]
    assert old['input_sha']==r['input_sha'] and int(old['candidate'])==int(r['incumbent'])
    x,y=int(r['incumbent']),int(r['candidate'])
    if 'query_hash' in old and old['query_hash']==r['query_hash']:same_q.append(r)
    if 100*(y-x)>3*x:
        details.append(dict(file=key,m=int(r['m']),l=int(r['l']),before=x,after=y,pct=100*(y-x)/x,
                            known_safe_gain=int(r['cut_gain']),active_pairs=int(r['reuse_actions']),
                            q_older=int(old['queries']) if 'queries' in old else None,q_candidate=int(r['queries'])))
out={key:inspect([r for r in B.values() if f(r)]) for key,f in {
    'all':lambda r:True,'l3':lambda r:int(r['l'])<=3,'l4_plus':lambda r:int(r['l'])>=4,
    'm_lt150':lambda r:int(r['m'])<150,'m150_to299':lambda r:150<=int(r['m'])<300,
    'm300_plus':lambda r:int(r['m'])>=300,'reuse_applied':lambda r:int(r['reuse_actions'])>0,
    'no_reuse':lambda r:int(r['reuse_actions'])==0
}.items()}
out['same_recorded_query_hash']=inspect(same_q)
out['over3pct_details']=sorted(details,key=lambda r:-r['pct'])
print(json.dumps(out,indent=2))
