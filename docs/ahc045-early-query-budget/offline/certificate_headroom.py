#!/usr/bin/env python3
"""Post-hoc headroom audit on *development* tapes. Not linked to the solver.
Derive only comparisons visible from public questions' canonical answer trees.
The omitted responses are reconstructed independently after official scoring.
"""
from pathlib import Path
from hashlib import sha256
from collections import defaultdict,deque
from math import isqrt
import csv,gzip,json,sys
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'tests'))
from verify_path_certificate import mst
root=Path(__file__).resolve().parent.parent
def edge(a,b):
    return (a,b) if a<b else (b,a)
def visible(asks,xy):
    """Recreate the deterministic interactive replies offline; no distances returned."""
    for q in asks:yield q,[(u,v) for u,v,_ in mst(q,xy)]
def witnesses(records):
    graph=defaultdict(set)
    for q,forest in records:
        adj=defaultdict(list)
        for u,v in forest:
            adj[u].append(v);adj[v].append(u)
        for x in q:
            todo=[(x,-1,())]
            while todo:
                u,p,path=todo.pop()
                if u>x and len(path)>1:graph[(x,u)].update(path)
                for v in adj[u]:
                    if v!=p:todo.append((v,u,path+(edge(v,u),)))
    return graph
def exchange(nodes,roads,graph,centres,transitive):
    memo={};moves=[]
    def reach(e):
        if not transitive:return graph.get(e,())
        if e not in memo:
            q=[e];found=set()
            while q:
                x=q.pop()
                for y in graph.get(x,()):
                    if y not in found:found.add(y);q.append(y)
            assert e not in found
            memo[e]=found
        return memo[e]
    def public(e):
        (x,y),(a,b)=[centres[v] for v in e];return isqrt((x-a)**2+(y-b)**2)
    current=set(roads)
    while True:
        adj={u:[] for u in nodes}
        for i,j in current:
            adj[i].append(j);adj[j].append(i)
        parent={nodes[0]:-1};sub={};entry={};tick=0
        q=[(nodes[0],0)]
        while q:
            u,phase=q.pop()
            if phase:sub[u]=tick;continue
            entry[u]=tick;tick+=1;q.append((u,1))
            for v in adj[u]:
                if v!=parent[u]:
                    assert v not in parent;parent[v]=u;q.append((v,0))
        assert len(entry)==len(nodes) and len(current)==len(nodes)-1
        best=None
        for e in current:
            if e not in graph:continue
            i,j=e;anchor=i if parent[i]==j else j
            def side(v):return entry[anchor]<=entry[v]<sub[anchor]
            old=public(e)
            for f in reach(e):
                u,v=f
                if u not in entry or v not in entry or side(u)==side(v):continue
                k=(int(f in graph),public(f)-old,f,e)
                if best is None or k<best:best=k
        if best is None:break
        _,_,f,e=best
        current.remove(e);current.add(f);moves.append((e,f,f not in graph[e]))
    return current,moves
def audit(r,p):
    tag=p.stem;split=tag.split('-')[1];assert tag.startswith('v5-d5_')
    k=r['file'];data=(root/'dev'/split/'in'/(k+'.txt')).read_bytes()
    tape=gzip.decompress((root/'raw'/tag/(k+'-nominee.out.gz')).read_bytes())
    assert sha256(tape).hexdigest()==r['output_sha'] and sha256(data).hexdigest()==r['input_sha']
    lines=data.splitlines();n,m,q,l,w=map(int,lines[0].split());sizes=list(map(int,lines[1].split()))
    centres=[]
    for z in lines[2:n+2]:
        a,b,c,d=map(int,z.split());centres.append(((a+b)//2,(c+d)//2))
    xy=[tuple(map(int,v.split())) for v in lines[n+2:]]
    def price(e):
        (x,y),(a,b)=[xy[v] for v in e];return isqrt((x-a)**2+(y-b)**2)
    out=tape.splitlines();nq=out.index(b'!');lines=out[nq+1:]
    asks=[tuple(map(int,x.split()[2:])) for x in out[:nq]]
    graph=witnesses(visible(asks,xy))
    assert all((price(f),f)<(price(e),e) for e,b in graph.items() for f in b)
    result=dict(split=split,file=k,seed=r['seed'],m=m,l=l,score=int(r['score']),cert_edges=sum(map(len,graph.values())),wire_gap=int(r['score'])-int(r['final_mst']))
    A=B=added=moved=direct=reviewed=0
    start=total=0
    for k in sizes:
        nodes=list(map(int,lines[start].split()))
        roads=set(edge(*map(int,u.split())) for u in lines[start+1:start+k]);start+=k
        before=sum(map(price,roads));total+=before
        if k<=l or not any(e in graph for e in roads):continue
        reviewed+=1
        a,act=exchange(nodes,roads,graph,centres,False)
        b,more=exchange(nodes,a,graph,centres,True)
        first=sum(map(price,a));second=sum(map(price,b))
        assert second<=first<=before
        assert all((price(f),f)<(price(e),e) for e,f,_ in act+more)
        A+=before-first;B+=first-second
        direct+=len(act);moved+=len(more);added+=sum(z for _,_,z in more)
    assert total==result['score'] and A+B<=result['wire_gap']
    result.update(groups_checked=reviewed,direct_moves=direct,direct_gain=A,transitive_moves=moved,indirect_links=added,transitive_extra=B)
    return result
def main():
    allrows=[]
    for p in sorted((root/'results').glob('v5-d5_*.csv')):
        for r in csv.DictReader(p.open()):
            if r['arm']=='nominee':allrows.append(audit(r,p))
    assert len(allrows)==46
    with (root/'results/certificate-development.csv').open('w') as f:
        w=csv.DictWriter(f,fieldnames=list(allrows[0]),lineterminator='\n');w.writeheader();w.writerows(allrows)
    stats={k:sum(x[k] for x in allrows) for k in list(allrows[0])[5:]}
    print(stats)
if __name__=='__main__':main()
