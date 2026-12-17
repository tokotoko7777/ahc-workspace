#!/usr/bin/env python3
"""Read back frozen synthetic bytes. Does not import the generator or benchmark."""
from collections import Counter
from hashlib import sha256
from itertools import combinations, product
import json
from pathlib import Path
import sys

def hash_(blob): return sha256(blob).hexdigest()

def decode(blob):
    i=0
    def take(c=4,s=False):
        nonlocal i
        if len(blob)-i < c:
            raise ValueError('short record')
        x=blob[i:i+c]
        i+=c
        return x if c==8 else int.from_bytes(x,'little',signed=s)
    assert take(8)==b'M3DTAPE1'
    k,n,w,m=[take() for _ in range(4)]
    coords=lambda: tuple(take(s=True) for _ in range(3))
    ends=[i]
    tubes=[coords() for _ in range(k)]
    ends.append(i)
    pts=[(coords(),take()) for _ in range(n)]
    ends.append(i)
    warm=[take() for _ in range(w)]
    ends.append(i)
    qs=[coords() for _ in range(m)]
    ends.append(i)
    assert i==len(blob)
    section=tuple(hash_(blob[a:b]) for a,b in zip(ends,ends[1:]))
    return tubes,pts,warm,qs,section

def exact_recipes(tubes):
    for d in (1,2,3):
        for colors in combinations(range(len(tubes)),d):
            for split in combinations(range(1,16),d-1):
                end=(0,)+split+(16,)
                weights=tuple(b-a for a,b in zip(end,end[1:]))
                key=d
                for t in range(3):
                    c,w=(colors[t],weights[t]) if t<d else (0,0)
                    key=(key<<10)|(c<<5)|w
                new_p=tuple(sum(w*tubes[c][k] for c,w in zip(colors,weights)) for k in range(3))
                yield (new_p,key)

def main():
    home=Path(sys.argv[1])
    observed=[]
    meta=json.loads((home/'manifest.json').read_text())
    expected={'q16-k15-cloud','q16-k17-corners','q16-k20-cloud','q16-k20-slim',
              'q16-k20-hot','q16-k20-same','tiny-n1','tiny-n8','tiny-hot32',
              'tiny-hot33','tiny-n128','tiny-n1024','tiny-n8192'}
    assert meta['format']=='M3DTAPE1' and meta['coord_range']==[0,1600000]
    assert meta['max_squared_distance']==7680000000000
    assert len(meta['rows'])==len(expected)
    for row in meta['rows']:
        name=row['tape']
        assert name.endswith('.m3t') and name[:-4] in expected
        expected.remove(name[:-4])
        b=(home/name).read_bytes()
        assert len(b)==row['bytes'] and hash_(b)==row['sha256']
        t,p,w,q,h=decode(b)
        assert h==tuple(row['sha_parts'][j] for j in ('tube','entries','warm','queries'))
        assert (len(t),len(p),len(w),len(q))==tuple(row[j] for j in ('tubes','points','warm','queries'))
        assert all(0<=a<=100000 for u in t for a in u)
        assert all(0<=a<=1600000 for u,_ in p for a in u)
        assert all(a%16==0 and 0<=a<=1600000 for u in q for a in u)
        assert set(w) <= set(range(len(p)))
        ranks={r for _,r in p}
        assert len(ranks)==len(p) and 0xffffffff not in ranks
        assert w==list(range(len(t) if t else min(4,len(p))))
        if t:
            assert p==list(exact_recipes(t))
            assert p[:len(t)]==[(tuple(16*a for a in u), (1<<30)|(i<<25)|(16<<20))
                                 for i,u in enumerate(t)]
        axes=list(zip(*(u for u,_ in p)))
        lo=list(map(min,axes));hi=list(map(max,axes))
        assert lo==row['lo'] and hi==row['hi']
        shifts=[]
        for l,r in zip(lo,hi):
            ans=0
            while ((r-l)>>ans)>=32: ans+=1
            shifts.append(ans)
        assert shifts==row['shifts']
        d=Counter(tuple((x-l)>>s for x,l,s in zip(u,lo,shifts)) for u,_ in p)
        assert len(d)==row['occupied_cells'] and max(d.values())==row['max_cell_points']
        if name.startswith('tiny-hot'):
            assert max(d.values())==(32 if name=='tiny-hot32.m3t' else 33)
            assert len(set(u for u,_ in p[2:]))>1
        observed.append(dict(tape=name,points=len(p),warm=len(w),queries=len(q),
                             native=t!=[],max_cell_points=max(d.values())))
    assert not expected
    assert {x.name for x in home.glob('*.m3t')}=={r['tape'] for r in observed}
    result=dict(status='artificial bytes read back; no C++ or times run',
                file_count=len(observed),n=sum(r['points'] for r in observed),
                queries=sum(r['queries'] for r in observed),rows=observed)
    print(json.dumps(result,indent=2,sort_keys=True))

if __name__=='__main__':
    main()
