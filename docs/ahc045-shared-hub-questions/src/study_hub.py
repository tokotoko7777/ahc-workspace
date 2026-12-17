#!/usr/bin/env python3
"""Three fixed question sets, shared later suffix; learning subprocess never reads true coordinates."""
import argparse,csv,hashlib,math,subprocess
from pathlib import Path
P=argparse.ArgumentParser()
P.add_argument('cohort',type=Path);P.add_argument('coverage',type=Path);P.add_argument('incumbent_capture',type=Path);P.add_argument('dest',type=Path)
a=P.parse_args()
ROOT=Path(__file__).resolve().parent.parent
a.dest.mkdir(parents=True)
def K(xy,cities):
    p={u:u for u in cities}
    def find(u):
        while p[u]!=u:
            p[u]=p[p[u]];u=p[u]
        return u
    def code(x,y):return math.isqrt((xy[x][0]-xy[y][0])**2+(xy[x][1]-xy[y][1])**2),x,y
    T=[]
    for d,x,y in sorted(code(x,y) for x in cities for y in cities if x<y):
        u,v=find(x),find(y)
        if u!=v:
            p[u]=v;T.append((d,x,y))
    assert len(T)==len(cities)-1
    return sorted(T,key=lambda z:z[1:])
def scores(xy,sizes,wire,L,groups=None):
    out=set();now=[];sum_plain=0;sum_oracle=0;sum_virtual=0
    for h,k in enumerate(sizes):
        g=list(map(int,next(wire).split()));now.append(g)
        assert len(g)==len(set(g))==k and out.isdisjoint(g)
        if groups is not None:assert groups[h]==g
        out.update(g);p={v:v for v in g}
        def root(u):
            while p[u]!=u:
                p[u]=p[p[u]];u=p[u]
            return u
        cost=0
        for _ in range(k-1):
            x,y=map(int,next(wire).split())
            u,v=root(x),root(y);assert u!=v
            p[u]=v
            cost+=math.isqrt((xy[x][0]-xy[y][0])**2+(xy[x][1]-xy[y][1])**2)
        # The small groups can be queried exactly subsequently; separately
        # score their exact MST as a diagnostic, never supply it to the solver.
        true_min=sum(x[0]for x in K(xy,g))
        assert cost>=true_min
        sum_plain+=cost;sum_oracle+=true_min;sum_virtual+=true_min if k<=L else cost
    assert out==set(range(len(xy)))
    return now,sum_plain,sum_virtual,sum_oracle
rows=[]
for r in csv.DictReader((a.cohort/'manifest.csv').open()):
    key=r['file']
    inp=(a.cohort/'in'/(key+'.txt')).read_bytes()
    assert hashlib.sha256(inp).hexdigest()==r['input_sha']
    raw=inp.splitlines();n,m,Q,L,W=map(int,raw[0].split())
    sizing=list(map(int,raw[1].split()));pub=b'\n'.join(raw[:n+2])+b'\n'
    xy=[tuple(map(int,z.split()))for z in raw[n+2:]]
    plan=(a.coverage/(key+'.public-plan')).read_text().splitlines()
    targets=int(plan[0].split()[1]);it=iter(plan[1+targets:])
    arms={}
    for arm in ('old','volume','packed'):
        s,k=next(it).split();assert s==arm
        arms[arm]=[]
        for _ in range(int(k)):
            t,*qq=map(int,next(it).split())
            assert 2<=t<=L and len(qq)==len(set(qq))==t and min(qq)>=0 and max(qq)<n
            arms[arm].append(qq)
    if str(a.incumbent_capture)!='-':
        c=(a.incumbent_capture/(key+'.raw')).read_bytes();questions,old_tree=c.split(b'!\n')
        q_old=[list(map(int,r.split()[2:]))for r in questions.splitlines()]
        groups,baseline,base_post_small,base_min=scores(xy,sizing,iter(old_tree.splitlines()),L)
        fixed_suffix=q_old[len(arms['old']):]
    else:
        c=subprocess.check_output([ROOT/'build/hub-wire','coarse'],input=pub+f"{len(arms['old'])}\n".encode())
        z=iter(c.splitlines())
        groups=[list(map(int,next(z).split()))for _ in sizing]
        assert [len(g)for g in groups]==sizing
        fixed_suffix=[list(map(int,next(z).split()))for _ in range(int(next(z)))]
        assert next(z,None) is None
        baseline=-1
    for mode in ('regroup','fixed'):
        reference=None;max_q=len(arms['old'])
        suffix=fixed_suffix if mode=='fixed' else []
        assert max_q+len(suffix)<=Q
        for arm,qs in arms.items():
            assert len(qs)==max_q
            tape=pub+f'{len(qs)+len(suffix)}\n'.encode()
            for nodes in qs+suffix:
                tape+=(' '.join(map(str,[len(nodes),*nodes]))+'\n').encode()
                tape+=b''.join(f'{x} {y}\n'.encode() for _,x,y in K(xy,nodes))
            if mode=='fixed':
                tape+=b''.join((' '.join(map(str,g))+'\n').encode()for g in groups)
            w=subprocess.run([ROOT/'build/hub-wire',mode],input=tape,capture_output=True,check=True,timeout=25)
            it=iter(w.stdout.splitlines())
            for method in ('common','conditional'):
                assert next(it)==('ARM '+method).encode()
                g,cost,price,minimum=scores(xy,sizing,it,L,groups if mode=='fixed' else None)
                rows.append(r|dict(mode=mode,arm=arm,method=method,queries=max_q+len(suffix),
                    cities=sum(map(len,qs+suffix)),plain=cost,post_small=price,ideal_mst=minimum,act_base=baseline,
                    tape_sha=hashlib.sha256(tape).hexdigest(),out_sha=hashlib.sha256(w.stdout).hexdigest()))
            assert next(it,None) is None
            (a.dest/f'{key}-{mode}-{arm}.out').write_bytes(w.stdout)
    print(key,'checked',flush=True)
with (a.dest/'matched.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=rows[0]);w.writeheader();w.writerows(rows)
