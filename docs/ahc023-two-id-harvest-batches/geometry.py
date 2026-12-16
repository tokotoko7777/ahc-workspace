#!/usr/bin/env python3
"""Topology-only features from newly generated development cases."""
import argparse,csv,json,sys
from pathlib import Path
from replay import parse
sys.setrecursionlimit(3000)
p=argparse.ArgumentParser()
p.add_argument('cohort',type=Path)
p.add_argument('csv',type=Path)
p.add_argument('baseline')
p.add_argument('out',type=Path)
a=p.parse_args()
case_data=json.loads((a.cohort/'manifest.json').read_text())
obs={}
for x in csv.DictReader(a.csv.open()):obs.setdefault(x['file'],{})[x['arm']]=int(x['score'])
whole=[]
for r in case_data:
    name=r['file']
    if name not in obs or a.baseline not in obs[name]:continue
    T,H,W,root,g,c= parse((a.cohort/'in'/f'{name}.txt').read_bytes())
    N=H*W
    pre=[-1]*N;low=[-1]*N;dfs=[];islands=[];gates=set()
    def visit(x,parent):
        pre[x]=low[x]=len(dfs);dfs.append(x)
        for y in g[x]:
            if y==parent:continue
            if pre[y]>=0:low[x]=min(low[x],pre[y]);continue
            visit(y,x);low[x]=min(low[x],low[y])
            size=len(dfs)-pre[y]
            if low[y]>=pre[x] and x!=root and 2<=size<=35:
                islands.append(size);gates.add(x)
    visit(root,-1)
    dist=[-1]*N;q=[root];dist[root]=0
    for v in q:
        for u in g[v]:
            if dist[u]<0:dist[u]=dist[v]+1;q.append(u)
    e=sum(len(z) for z in g)//2
    dif={key:int(val)-obs[name][a.baseline] for key,val in obs[name].items()}
    whole.append(r|dict(edges=e,islands=len(islands),island_gates=len(gates),island_cells=sum(islands),
                      max_dist=max(dist),sum_dist=sum(dist),diff=dif))
a.out.write_text(json.dumps(whole,indent=2)+'\n')
