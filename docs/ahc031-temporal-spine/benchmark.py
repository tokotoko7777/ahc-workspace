#!/usr/bin/env python3
"""AHC031 official absolute cost, independent union-of-boundary bitsets."""
import hashlib
import json
from statistics import mean


def sha(x):
    return hashlib.sha256(x).hexdigest()


def replay(inp,answer):
    w,d,n,*req=map(int,inp.split())
    coord=list(map(int,answer.split()))
    assert 5<=d<=50 and 5<=n<=50 and w==1000
    assert len(req)==d*n and len(coord)==4*d*n
    area=0;h=v=0;unch=0;full_days=0;old=None
    partitions=[]; widths=[]
    for a in range(d):
        horizontal={};vertical={}
        seg=[]
        for j in range(n):
            pos=a*n+j
            y0,x0,y1,x1=coord[4*pos:4*pos+4]
            assert 0<=y0<y1<=w and 0<=x0<x1<=w
            for l,t,r,b in seg:
                assert max(l,y0)>=min(r,y1) or max(t,x0)>=min(b,x1),(a,j)
            seg.append((y0,x0,y1,x1))
            area+=100*max(0,req[pos]-(y1-y0)*(x1-x0))
            for y in (y0,y1):
                if 0<y<w:horizontal[y]=horizontal.get(y,0)|(((1<<(x1-x0))-1)<<x0)
            for x in (x0,x1):
                if 0<x<w:vertical[x]=vertical.get(x,0)|(((1<<(y1-y0))-1)<<y0)
        partition=tuple(i for i in range(1,n) if seg[i-1][1::2]!=seg[i][1::2])
        partitions.append(partition); widths.append(tuple(sorted(vertical)))
        full_days+=sum((y1-y0)*(x1-x0) for y0,x0,y1,x1 in seg)==w*w
        if a:
            hh=sum((horizontal.get(k,0)^old[0].get(k,0)).bit_count()
                   for k in horizontal.keys()|old[0].keys())
            vv=sum((vertical.get(k,0)^old[1].get(k,0)).bit_count()
                   for k in vertical.keys()|old[1].keys())
            h+=hh;v+=vv;unch+=not vv
        old=(horizontal,vertical)
    assert full_days==d  # every study arm tiles the hall
    slack=[w*w-sum(req[i*n:(i+1)*n]) for i in range(d)]
    return dict(score=1+area+h+v,area=area,h=h,v=v,d=d,n=n,min_slack=min(slack),
                mean_slack=round(mean(slack),3),cols=len(partitions[0])+1,unchanged_vertical_days=unch,
                regimes_actual=1+sum(x!=y for x,y in zip(widths,widths[1:])),
                group_sha256=sha(json.dumps(partitions[0]).encode()))

