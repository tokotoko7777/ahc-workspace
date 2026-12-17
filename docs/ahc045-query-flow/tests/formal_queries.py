"""Stage-by-stage measurement and matched actual-query subgroups; descriptive only."""
from pathlib import Path
import argparse,csv,json,statistics
p=argparse.ArgumentParser()
p.add_argument('previous',type=Path,help='frozen64-equivalent compact cases-*.csv')
a=p.parse_args()
here=Path('authentic')
def read(d,g):
    o={}
    for f in sorted(d.glob(g)):
        for r in csv.DictReader(f.open()):
            k=r['file'];assert k not in o;o[k]=r
    assert len(o)==3000
    return o
now=read(here/'rows','formal-*.csv');old=read(a.previous,'cases-*.csv');meta=read(here/'audit','cases-*.csv')
z=[]
for k,b in sorted(now.items()):
    r=old[k];x=meta[k]
    assert b['input_sha']==r['input_sha']==x['input_sha'] and b['score']==x['candidate'] and r['candidate']==x['incumbent']
    w={'file':k,'old_q':int(r['queries']),'old':int(r['candidate']),'new':int(x['candidate']),'m':int(x['m']),'l':int(x['l'])}
    E,B,S,A,L,F=[int(b[h]) for h in ['early','boundary','small','adapt','late','final']]
    assert 0<=E<=B<=S<=A<=L<=F==int(b['queries'])<=400
    w.update({'early':E,'boundary_q':B-E,'exact_small_q':S-B,'adaptive_q':A-S,'original_late_q':L-A,
              'candidate_late_q':F-L,'q':F,'mandatory':int(b['mandatory']),'passive':int(b['passive']),
              'far_q':int(b['far_q']),'far_solved':int(b['far_solved']),'core_gain':int(b['core_gain'])})
    assert F-L==int(b['core_q'])
    z.append(w)
def summary(q):
    if not q:return dict(n=0)
    O=sum(r['old'] for r in q);T=sum(r['new'] for r in q)
    return dict(n=len(q),raw_old=O,raw_new=T,pct=(T-O)/O*100,
                W=sum(r['new']<r['old'] for r in q),T=sum(r['new']==r['old'] for r in q),
                L=sum(r['new']>r['old'] for r in q),
                queries=dict((s,sum(r[s] for r in q)) for s in list(q[0])[6:]))
blocks=dict(all=z,same_actual=[r for r in z if r['old_q']==r['q']],fewer=[r for r in z if r['q']<r['old_q']],more=[r for r in z if r['q']>r['old_q']],
            late=[r for r in z if r['candidate_late_q']>0],no_late=[r for r in z if r['candidate_late_q']==0])
out={k:summary(v) for k,v in blocks.items()}
for k,v in out.items():print(k,v)
assert sum(out[k]['n'] for k in ('same_actual','fewer','more'))==3000
for i in range(0,len(z),300):
    with (here/'audit'/f'questions-{i//300:02}.csv').open('w') as f:
        w=csv.DictWriter(f,fieldnames=list(z[0]),lineterminator='\n');w.writeheader();w.writerows(z[i:i+300])
(here/'audit'/'question-summary.json').write_text(json.dumps(out,indent=1)+'\n')
