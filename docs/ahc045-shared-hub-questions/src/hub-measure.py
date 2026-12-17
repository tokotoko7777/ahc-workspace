#!/usr/bin/env python3
"""Fixed planning experiment. The candidate process only receives public rectangles."""
import argparse,csv,collections,math,subprocess,hashlib
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('cohort',type=Path);p.add_argument('dest',type=Path)
q=p.parse_args()
ROOT=Path(__file__).resolve().parent.parent
bdir=q.dest.resolve();bdir.mkdir(parents=True)
rows=[]
for r in csv.DictReader((q.cohort/'manifest.csv').open()):
    name=r['file'];b=(q.cohort/'in'/(name+'.txt')).read_bytes()
    assert r['input_sha']==hashlib.sha256(b).hexdigest()
    lines=b.splitlines()
    n,m,Q,L,W=map(int,lines[0].split());assert n==800
    public=b'\n'.join(lines[:n+2])+b'\n'
    plan=subprocess.check_output([ROOT/'build/hub-question'],input=public)
    (bdir/(name+'.public-plan')).write_bytes(plan)
    k=iter(plan.decode().splitlines())
    header=next(k).split();assert header[0]=='TASKS'
    n_tasks,n_buckets,n_packed,n_injected=map(int,header[1:])
    tasks=[]
    for _ in range(n_tasks):
        x,a,c,w,h=next(k).split();x,a,c,h=map(int,(x,a,c,h))
        assert len({x,a,c})==3 and a<c
        tasks.append((x,a,c,float(w),h))
    hidden=[tuple(map(int,g.split())) for g in lines[n+2:]]
    assert len(hidden)==n
    def key(x,y):
        x,y=sorted((x,y))
        a,b=hidden[x];c,d=hidden[y]
        return math.isqrt((a-c)**2+(b-d)**2),x,y
    def witnesses(cities):
        parent=dict((u,u) for u in cities)
        def root(x):
            while parent[x]!=x:
                parent[x]=parent[parent[x]];x=parent[x]
            return x
        e=set();neigh=collections.defaultdict(list)
        for _,x,y in sorted(key(x,y) for x in cities for y in cities if x<y):
            u,v=root(x),root(y)
            if u!=v:
                parent[u]=v;e.add((x,y));neigh[x].append(y);neigh[y].append(x)
        def path(x,t,last=-1):
            if x==t:return []
            for u in neigh[x]:
                if u==last:continue
                m=path(u,t,x)
                if m is not None:return [tuple(sorted((x,u)))]+m
        covered=[];s=set(cities)
        for j,(x,a,b,_,_) in enumerate(tasks):
            if not {x,a,b}<=s:continue
            u,v=tuple(sorted((x,a))),tuple(sorted((x,b)))
            if (u in e)==(v in e):continue
            smaller,bigger=(a,b) if u in e else (b,a)
            if tuple(sorted((x,smaller))) in path(x,bigger):
                assert key(x,smaller)<key(x,bigger)
                covered.append(j)
        return covered, e
    for arm in ['old','volume','packed']:
        tag,t=next(k).split();assert tag==arm
        qs=[]
        for j in range(int(t)):
            l,*ids=map(int,next(k).split());ids=sorted(ids)
            assert 2<=l<=L and l==len(ids)==len(set(ids)) and min(ids)>=0 and max(ids)<n
            qs.append(ids)
        assert len(qs)<=64
        seen=collections.Counter();gained=[]
        for s in qs:
            proved,_=witnesses(s)
            gained.append(sum(j not in seen for j in proved))
            seen.update(proved)
        known=sum(tasks[j][3] for j in seen)
        rows.append(r|dict(arm=arm,queries=len(qs),volume=sum(map(len,qs)),targets=n_tasks,
            buckets=n_buckets,packets=n_packed,injected=(n_injected if arm=='packed' else 0),
            proved=len(seen),merit=round(known,6),multi=sum(x>1 for x in gained),
            cities=len({tasks[j][0] for j in seen}),groups=len({tasks[j][4] for j in seen})))
    assert next(k,None) is None
with (bdir/'coverage.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=rows[0]);w.writeheader();w.writerows(rows)
for a in ['old','volume','packed']:
    rr=[r for r in rows if r['arm']==a]
    print(a,{k:round(sum(r[k]for r in rr),4)for k in ('queries','volume','proved','merit','multi','cities','groups','injected')})
