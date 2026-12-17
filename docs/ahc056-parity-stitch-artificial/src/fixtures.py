"""Exact walks in bounds fixed in the protocol. No calls to external generators."""
from functools import lru_cache
from pathlib import Path
from collections import deque
import json,sys

B=5
D=(-B,B,-1,1)
WALLS=(("2x2-open",2,2,4,()),("2x3-open",2,3,6,()),
       ("2x3-cycle",2,3,6,((1,6),)),
       ("3x3-open",3,3,4,()),
       ("3x3-dogleg",3,3,4,((1,6),(5,6))))
HANDS=(
 ("manual7",(17,18,19,14,9,8,7,12),[3,3,0,0,2,2,1],2),
 ("manual8",(11,12,7,8,13,14,19,18,23),[3,0,3,1,3,1,2,1],3)
)

def make(h,w,closed):
    active={r*B+c for r in range(h) for c in range(w)}
    edges=tuple((a,a+dx) for a in sorted(active) for dx in (1,B)
                if a+dx in active and (a+dx)//B-a//B==(dx==B)
                and (a,a+dx) not in closed)
    adj=[[] for j in range(B*B)]
    for p,q in edges:
        adj[p].append(q);adj[q].append(p)
    for row in adj:
        row.sort(key=lambda n: n) # BFS distance needs no tie order
    return active,edges,adj

def collect(region):
    name,h,w,kmax,closed=region
    a,e,ad=make(h,w,closed)
    dist={}
    for z in a:
        table={z:0}
        q=deque([z])
        while q:
            d=q.popleft()
            for g in ad[d]:
                if g not in table:
                    table[g]=table[d]+1
                    q.append(g)
        assert set(table)==a
        dist[z]=table

    @lru_cache(None)
    def order_paths(p,q):
        if p==q:return ((),)
        out=[]
        for k,delta in enumerate(D):
            v=p+delta
            if v in ad[p] and dist[q][v]==dist[q][p]-1:
                out.extend((k,*r) for r in order_paths(v,q))
        assert out
        return tuple(out)

    all_paths={}
    representations=0
    def visit(goals,ds):
        nonlocal representations
        if ds:
            if ds not in all_paths or goals<all_paths[ds]:
                all_paths[ds]=goals
            representations+=1
        if len(goals)==kmax:return
        for x in sorted(a-set(goals)):
            if len(ds)+dist[x][goals[-1]]<=12:
                for path in order_paths(goals[-1],x):
                    visit((*goals,x),(*ds,*path))
    visit((0,),())
    selected=[]
    for j,(path,goals) in enumerate(sorted(all_paths.items())):
        selected.append((f'{name}_{j:05d}',e,goals,path,0))
    return selected,representations

def main(dest):
    out=Path(dest)
    out.mkdir()
    trials=[];meta={}
    for group in WALLS:
        rows,n_raw=collect(group)
        trials+=rows
        meta[group[0]]={"n":len(rows),"raw_count":n_raw,"limit":group[3],"length_upper":12}
    _,edges,_=make(5,5,())
    for name,goals,ds,m in HANDS:
        assert tuple(y-x for x,y in zip(goals,goals[1:]))==tuple(D[k]for k in ds)
        trials.append((name,edges,goals,ds,m))
    def one(r):
        name,e,goal,ds,m=r
        return " ".join(map(str,(name,len(e),len(goal),len(ds),m,*[v for x in e for v in x],*goal,*ds)))
    (out/"traces.in").write_text(f"{len(trials)}\n"+"\n".join(map(one,trials))+"\n")
    (out/"traces.json").write_text(json.dumps(trials,ensure_ascii=False,separators=(",",":"))+"\n")
    (out/"boards.json").write_text(json.dumps(meta,sort_keys=True,indent=2)+"\n")

if __name__=="__main__":
    assert len(sys.argv)==2
    main(sys.argv[1])
