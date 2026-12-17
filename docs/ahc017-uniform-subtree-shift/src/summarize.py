import csv,hashlib,json,sys
from pathlib import Path
r=Path(sys.argv[1])
def parse(p):
    return {k:int(v) for k,v in (x.split('=',1) for x in p.read_text().split() if '=' in x)}
measures={}
for mode in (0,2,4,6):
    z={}
    for f in sorted(r.glob(f'*arm{mode}.txt')):
        assert (r/(f.stem+'.out')).read_bytes()==(r/(f.stem.replace(f'arm{mode}','arm0')+'.out')).read_bytes()
        for k,v in parse(f).items():
            if k=='digest':continue
            z[k]=z.get(k,0)+v
    assert z['floor_proposals']==8*2300 and z['floor_accepted']==439 and z['floor_updates']==564703
    for k,v in z.items(): 
        if k.startswith(('bad_','shift_dist_diff','shift_parent_diff','shift_conn_diff','shift_sum_diff','parent_nodes')):
            assert v==0,(mode,k,v)
    measures[str(mode)]=z
times={}
for n in ('timing','mixed-timing','early-timing'):
    out={}
    for f in sorted((r/n).glob('*.txt')):
        q=[z.split() for z in f.read_text().splitlines()]
        assert len(q)%2==0
        assert len({tuple(t[k] for k in (2,3,4,6)) for t in q})==1
        for z in q:out[z[0]]=out.get(z[0],0.)+float(z[1])
    times[n]=out
obj={'fixed':measures,'timings':times}
print(json.dumps(obj,indent=2))
