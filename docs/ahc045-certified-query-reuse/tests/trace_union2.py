"""Deliberate entire-group probe diagnostic, same prior tape, true positions after proposal freeze."""
from collections import defaultdict,Counter
from itertools import combinations,product
from functools import lru_cache
from pathlib import Path
import argparse,json,math
from verify_path_certificate import mst
from two_leaf_invariants import route
p=argparse.ArgumentParser()
p.add_argument('--count',type=int,default=5)
a=p.parse_args()
root=Path(__file__).resolve().parent.parent
out=defaultdict(Counter)
for p in (root/'results/trace').glob('[0-9]*.json'):
    trace=json.loads(p.read_text());s=trace['record']; d=root/'dev'/s['split']
    row=next(z for z in json.loads((d/'manifest.json').read_text())['rows'] if z['seed']==s['seed'])
    group={};known={};probes=defaultdict(dict);offers=defaultdict(list)
    for r in trace['trace']:
        k,*f=r.split()
        if k=='D2GROUP':
            b,n,*x=map(int,f);group[b]=x[:n];known[b]=list(zip(x[n::2],x[n+1::2],strict=True))
        elif k=='D2QUERY':
            _,b,u,v,w=map(int,f[:5]);probes[b][u]=max(probes[b].get(u,-1e50),float(f[5]))
        elif k=='D2OFFER':
            _,b,u,w,_=map(int,f[:5]);offers[b].append((u,w))
    # All probe choices are based on one unchanged public-software tape.
    choice={}
    for b,S in group.items():
        if len(S)+1<=s['l']:
            choice[b]=sorted(probes[b], key=lambda v:(-probes[b][v], v))[:a.count]
    xy=[tuple(map(int,r.split())) for r in (d/'in'/(row['file']+'.txt')).read_text().splitlines()[802:]]
    @lru_cache(None)
    def tree(S):return tuple(mst(S,xy))
    @lru_cache(None)
    def cost(S):return sum(e[2] for e in tree(S))
    def cost_from(G):return cost(tuple(sorted(G)))
    metrics=Counter(cases=1)
    for b,U in choice.items():
        S=set(group[b]);orig=cost_from(S)
        deg=defaultdict(list)
        for x,y in known[b]:deg[x].append(y);deg[y].append(x)
        current=max([0]+[orig-cost_from(S-{w}|{u}) for u,w in offers[b]])
        local1=local2=0
        for u in U[:3]:
            T=tree(tuple(sorted(S|{u})))
            adj=defaultdict(list)
            for x,y,z in T:adj[x].append(y);adj[y].append(x)
            metrics['single_questions']+=1
            for w in S:
                if adj[w]!=[u]:continue
                new=S-{w}|{u}
                sub=tuple((x,y,z) for x,y,z in T if x in new and y in new)
                assert len(sub)==len(new)-1 and sub==tree(tuple(sorted(new)))
                g=orig-sum(z for _,_,z in sub);assert g>=0
                metrics['single_cert']+=1
                metrics['old_interior_replaced']+=len(deg[w])>1
                local1=max(local1,g)
        if len(S)+2<=s['l']:
            for u,v in list(combinations(U,2))[:3]:
                T=tree(tuple(sorted(S|{u,v})))
                adj=defaultdict(list)
                for x,y,z in T:adj[x].append(y);adj[y].append(x)
                metrics['double_questions']+=1
                for w,z in product([q for q in S if adj[q]==[u]],[q for q in S if adj[q]==[v]]):
                    assert w!=z
                    new=S-{w,z}|{u,v}
                    sub=tuple((x,y,z) for x,y,z in T if x in new and y in new)
                    assert len(sub)==len(new)-1 and sub==tree(tuple(sorted(new)))
                    g=orig-sum(t for _,_,t in sub);assert g>=0
                    metrics['double_cert']+=1
                    local2=max(local2,g)
        metrics['single_vs_old']+=max(0,local1-current)
        metrics['double_vs_old_and_single']+=max(0,local2-max(local1,current))
        metrics['group_has_double']+=local2>0
    out[s['split']].update(metrics)
print(json.dumps(out,indent=2))
