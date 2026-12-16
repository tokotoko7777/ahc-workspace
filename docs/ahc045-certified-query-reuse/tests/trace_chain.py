"""Freeze our candidate merged questions before applying any true-coordinate diagnostics."""
from collections import defaultdict,Counter
from functools import lru_cache
from itertools import combinations,product
from pathlib import Path
import json,sys
from verify_path_certificate import mst
from two_leaf_invariants import route
root=Path(__file__).resolve().parent.parent
d=root/'results/trace'
out=defaultdict(Counter)
for p in sorted(d.glob('[0-9]*.json')):
    trace=json.loads(p.read_text());a=trace['record'];x=root/'dev'/a['split']
    row=next(r for r in json.loads((x/'manifest.json').read_text())['rows'] if r['seed']==a['seed'])
    # These were stored prospectively by the real solver, not newly chosen using truth.
    groups={};qs=defaultdict(list);proved=defaultdict(list)
    for rec in trace['trace']:
        tag,*v=rec.split()
        if tag=='D2GROUP':
            h,k,*s=map(int,v);groups[h]=s[:k]
        elif tag=='D2QUERY':
            A,B,u,vv,w=map(int,v[:5]);qs[B].append((A,u,vv,w,float(v[5])))
        elif tag=='D2OFFER':
            A,B,u,w,_=map(int,v[:5]);proved[B].append((A,u,w))
    selected=[]
    for B,l in qs.items():
        options=[]
        for r,s in combinations(l,2):
            A,u,v,w,j=r; H,x,y,z,k=s
            t=tuple(sorted({u,v,w,x,y,z}))
            if A!=H and u!=x and w!=z and v not in (w,z) and y not in (w,z) and len(t)<=a['l']:
                options.append((j+k,r,s,t))
        selected.extend((B,r,s,t) for _,r,s,t in sorted(options,reverse=True)[:4])
    # Only now load actual coordinates, after all possible probe choices are fixed.
    xy=[tuple(map(int,line.split())) for line in (root/'dev'/a['split']/'in'/(row['file']+'.txt')).read_text().splitlines()[802:]]
    @lru_cache(None)
    def tree(V):return tuple(mst(V,xy))
    @lru_cache(None)
    def cost(V):return sum(z for _,_,z in tree(V))
    qcount=0;useful=0;new_bound=0;direct=0;chainonly=0;groups_max=defaultdict(int)
    for B,r,s,t in selected:
        qcount+=1
        A,u,v,w,_=r;H,x,y,z,_=s
        T=tree(t)
        old=groups[B];keep=set(old)-{w,z}
        p1=route(T,v,w);p2=route(T,y,z)
        if len(p1)<=2 or len(p2)<=2:continue
        valid={u,x}|keep
        def inspect(path):
            arr=[]
            for i,j in zip(path,path[1:]):
                if i in valid and j in valid and ({i,j}&{u,x}):
                    # Distinguish the two entered vertices and collapse all retained nodes to root.
                    d=tuple(sorted((i if i in (u,x) else -1,j if j in (u,x) else -1)))
                    arr.append(d)
            return arr
        effect=[(e,f) for e,f in product(inspect(p1),inspect(p2)) if e!=f and set(e+f)=={-1,u,x}]
        if not effect:continue
        useful+=1
        direct+=p1[1]==u and p2[1]==x
        chainonly+=all(not (-1 in e and -1 in f) for e,f in effect)
        g=cost(tuple(sorted(old)))-cost(tuple(sorted(keep|{u,x})));assert g>=0
        groups_max[B]=max(groups_max[B],g)
    for B,z in groups_max.items():
        o=tuple(sorted(groups[B]));b=cost(o)
        single=max([0]+[b-cost(tuple(sorted(u if c==w else c for c in o))) for _,u,w in proved[B]])
        new_bound+=max(0,z-single)
    out[a['split']].update(dict(cases=1,tested=qcount,certified=useful,direct=direct,chain_required=chainonly,
                                disjoint_relaxed_delta_above_per_group_single=new_bound))
print(json.dumps(out,indent=2))
