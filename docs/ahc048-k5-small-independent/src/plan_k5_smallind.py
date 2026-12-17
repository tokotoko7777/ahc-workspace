#!/usr/bin/env python3
"""Select only by public K/T/D generator controls; never read an output or a score."""
from pathlib import Path
import csv,hashlib,sys
def get(p):return list(csv.DictReader((p/'meta.csv').open()))
def h(x):return hashlib.sha256(x).hexdigest()
def select(root):
    text=[]
    types=[
        ('natural-long', 'k5-smallind-natural-pool', 4, 5, None, None),
        ('boundary', 'k5-smallind-boundary', 4, 5, 14005, None),
        ('high-d', 'k5-smallind-d-boundary', 2, 5, 14005,10000),
        ('high-d', 'k5-smallind-d-long', 2, 5, 64000,10000),
        ('off-k4-positive', 'k5-smallind-off-k4-positive', 2, 4, 12004,None),
        ('off-k4-short', 'k5-smallind-off-k4-short', 2, 4, 4000,None),
        ('off-k5-edge', 'k5-smallind-off-k5-edge', 2, 5, 14004,None),
        ('off-k5-short', 'k5-smallind-off-k5-short', 2, 5, 4000,None),
    ]
    order={}
    for cat,key,n,K,T,D in types:
        p=root/key
        r=get(p)
        if T is None:r=[x for x in r if int(x['T'])>=16000]
        assert len(r)>=n
        for z in r[:n]:
            f=p/'in'/(z['file']+'.txt')
            b=f.read_bytes()
            assert h(b)==z['sha256']
            n0,k,h0,t,d=map(int,b.splitlines()[0].split())
            assert (n0,k,h0,t,d)==(20,K,1000,int(z['T']),int(z['D']))
            assert T is None or t==T
            assert D is None or d==D
            pos=order.get(cat,0);order[cat]=pos+1
            slug=f'{cat}-{pos:02}'
            eligible=K==5 and t>=14005
            assert eligible!=cat.startswith('off-')
            text.append(dict(file=slug,seed=z['seed'],sha256=z['sha256'],K=K,T=t,D=d,cohort=cat,
                             input_path=str(f),source_position=z['file'],cohort_pos=pos,eligible=int(eligible),
                             live_order=(['ABD','BDA','DAB','DBA'][pos] if eligible else ['A1 D1 D2 A2','D2 A2 A1 D1'][pos]),
                             clock_replay=int(not eligible and pos==0)))
    assert len(text)==len({r['sha256'] for r in text})==len({r['seed'] for r in text})==20
    return text
if __name__=='__main__':
    t=select(Path(sys.argv[1]))
    p=Path(sys.argv[2]);p.parent.mkdir(exist_ok=False)
    with p.open('x') as f:
        w=csv.DictWriter(f,t[0].keys());w.writeheader();w.writerows(t)
    print(len(t),'seed/hash distinct')
