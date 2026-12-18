#!/usr/bin/env python3
import argparse, gzip, json, hashlib, subprocess, math
from pathlib import Path
from matching_tape import parse_case,tape
from compare_locked import mst,weights,connect

def proof_graph(n,qr):
    arc={}
    for q,t in qr:
        e={tuple(sorted(x)) for x in t}
        adj={v:[] for v in q}
        for a,b in t:
            adj[a].append(b);adj[b].append(a)
        for a in q:
            stack=[(a,-1,())]
            while stack:
                here,prev,path=stack.pop()
                if here>a and len(path)>=2:
                    arc.setdefault(a*n+here,set()).update(path)
                for b in adj[here]:
                    if b!=prev:
                        b0,b1=sorted((here,b))
                        stack.append((b,here,path+(b0*n+b1,)))
    return arc

def main():
    p=argparse.ArgumentParser()
    for x in ['root','trial','kernel','out']:p.add_argument(x,type=Path)
    a=p.parse_args()
    j=json.loads((a.root/'dev/original.json').read_text())
    output=[]
    for v in j:
        name=v['split']+'-'+v['file']
        f=a.trial/(name+'-base.out.gz')
        if not f.is_file():continue
        raw=(a.root/'dev'/v['split']/'in'/(v['file']+'.txt')).read_bytes()
        assert hashlib.sha256(raw).hexdigest()==v['sha256']
        n,c,loc=parse_case(raw);L=int(v['L'])
        _,d=weights(raw)
        questions,g,orig=tape(c,gzip.decompress(f.read_bytes()))
        qr=[(q,mst(q,d)) for q in questions]
        arc=proof_graph(n,qr)
        a0=[[min(x,y)*n+max(x,y) for x,y in T] for T in orig]
        b=[]
        b.extend([n,len(c),L])
        for loc0 in loc:b.extend(loc0)
        for G,T in zip(g,orig):
            b.extend([len(G),*G])
            for e in T:b.extend(e)
        b.append(len(qr))
        for q,T in qr:
            b.extend([len(q),*q])
            for e in T:b.extend(e)
        inp=' '.join(map(str,b)).encode()
        sc=lambda rows:sum(d(*divmod(e,n)) for row in rows for e in row)
        score=sc(a0)
        ideal=sum(sum(d(*e) for e in mst(G,d)) for G in g)
        floor=min_forest_bound(n,len(g),d)
        reach=set()
        for q,T in qr:
            reach.update(T)
        ideal_set={e for G in g if len(G)>L for e in mst(G,d)}
        rr={}
        for mode,maxwork in ((1,250000),(2,250000),(1,1000000)):
            o=subprocess.check_output([a.kernel,str(mode),str(maxwork)],input=inp,timeout=4)
            lines=iter(o.splitlines());ct,wk,bk,limited=map(int,next(lines).split());assert wk<=maxwork
            t=[row[:] for row in a0];xs=[]
            for _ in range(ct):
                j,old,new,dep,via,proxy=map(int,next(lines).split())
                assert len(g[j])>L and old in t[j] and new not in t[j]
                lhs=divmod(old,n);rhs=divmod(new,n)
                assert set(rhs)<=set(g[j])
                if dep==1:assert via==-1 and new in arc.get(old,())
                else:assert dep==2 and via in arc.get(old,()) and new in arc.get(via,())
                assert (d(*rhs),rhs)<(d(*lhs),lhs)
                saving=d(*lhs)-d(*rhs);assert saving>=0
                t[j][t[j].index(old)]=new
                assert len(set(connect(g[j],[divmod(e,n) for e in t[j]]).values()))==1
                xs.append(dict(group=j,old=old,new=new,depth=dep,via=via,proxy=proxy,saving=saving))
            for row in t:
                b=list(map(int,next(lines).split()))
                assert len(row)==b[0] and row==b[1:]
            assert next(lines,None) is None
            assert sc(t)+sum(x['saving'] for x in xs)==score
            rr[f'd{mode}_{maxwork}']=dict(saved=score-sc(t),checks=wk,blocks=bk,limited=bool(limited),steps=xs)
        z=dict(name=name,score=score,ideal_partition=ideal,forest_lower_bound=floor,M=int(v['M']),L=L,W=int(v['W']),
             oracle_large_edges=len(ideal_set),oracle_large_edges_seen=len(ideal_set&reach),arms=rr)
        output.append(z)
        print(name,score,ideal,floor,len(ideal_set),len(ideal_set&reach),[x['saved'] for x in rr.values()],flush=True)
    a.out.write_text(json.dumps(output,indent=2)+'\n')
    print('SUM',len(output),*(sum(x[k] for x in output) for k in ['score','ideal_partition','forest_lower_bound','oracle_large_edges','oracle_large_edges_seen']))
    if output:
        print('SAVED',{a:sum(z['arms'][a]['saved'] for z in output) for a in output[0]['arms']})
def min_forest_bound(n,m,d):
    key=[10**9]*n;key[0]=0
    w=[]
    for j in range(n):
        i=min(range(n),key=key.__getitem__)
        w.append(key[i]);key[i]=10**9+1
        for k in range(n):
            if key[k]>10**9:continue
            z=d(i,k)
            if z<key[k]:key[k]=z
    return sum(sorted(w)[:n-m+1])
if __name__=='__main__':main()

