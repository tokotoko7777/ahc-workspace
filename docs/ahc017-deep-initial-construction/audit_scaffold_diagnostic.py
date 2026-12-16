#!/usr/bin/env python3
"""Recreate all scaffold weight sums in Python integers to audit preliminary int diagnostics."""
from pathlib import Path
import argparse,json,re
p=argparse.ArgumentParser()
p.add_argument('run',type=Path)
a=p.parse_args()
names={'slight':1,'pressure':2,'spread':3}
suite=a.run/'frontier-scaffold-init.shards'
largest=0; seen=0
for raw in sorted(suite.glob('*.json')):
    if len(raw.name.split('.'))!=3:continue
    z=json.loads(raw.read_text())
    arm=z['arm']
    if arm not in names:continue
    lines=(a.run/'in'/(z['file']+'.txt')).read_text().splitlines()
    n,m,d,k=map(int,lines[0].split())
    es=[tuple(map(int,s.split())) for s in lines[1:m+1]]
    use=[0]*m
    total=0
    mode=names[arm]
    average=max(1,sum(e[2] for e in es)//m)
    mask=(1<<64)-1
    rng=0xe3b034850ab4c1e7
    for day in range(d):
        order=[]
        for i,(u,v,w) in enumerate(es):
            rng^=(rng<<13)&mask
            rng^=rng>>7
            rng^=(rng<<17)&mask
            zz=((rng>>23)&((1<<32)-1))%1_000_000
            rank=w*32+average*use[i]*(8 if mode==1 else 18 if mode==2 else 5)+(zz*average*(1 if mode==1 else 4 if mode==2 else 12)//1_000_000)
            order.append((rank,i))
        order.sort()
        uf=[-1]*n
        def find(x):
            while uf[x]>=0:
                if uf[uf[x]]>=0:uf[x]=uf[uf[x]]
                x=uf[x]
            return x
        count=0
        for _,i in order:
            u,v,w=es[i];x=find(u-1);y=find(v-1)
            if x==y:continue
            if uf[x]>uf[y]:x,y=y,x
            uf[x]+=uf[y];uf[y]=x
            use[i]+=1;total+=w;count+=1
            if count==n-1:break
        assert count==n-1
    d0={k:int(v) for k,v in re.findall(r'(\w+)=(-?\d+)',z['metrics'])}
    assert d0['scaffold_trees']==d
    assert d0['scaffold_path_sum']==total<2**31,(raw,d0['scaffold_path_sum'],total)
    largest=max(largest,total);seen+=1
print(f'{seen} independently reconstructed earlier diagnostic sums exactly match Python; max {largest} < 2^31')
