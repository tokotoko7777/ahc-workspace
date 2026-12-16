#!/usr/bin/env python3
"""OFFLINE DEVELOPMENT ONLY: quantify the remaining move-family headroom using known generator truth."""
import argparse,bisect,csv,hashlib,itertools,math,re
from collections import Counter
from pathlib import Path
from bench import official,replay
p=argparse.ArgumentParser()
for k in ('official','solver','inputs','metadata','out'):p.add_argument(k,type=Path)
p.add_argument('--steps',type=int,default=3)
a=p.parse_args()
def val(g,w):
    return [sum(w[i] for i in s) for s in g]
def absolute(g,w):
    v=val(g,w);D=len(v);z=sum(t*t for t in v)*D-sum(v)**2
    return 1+(math.isqrt(40000*z)//D+1)//2
def subsets(g,w,k):
    out=[(0,())]
    for j in range(1,k+1):
        out.extend((sum(w[i] for i in t),t) for t in itertools.combinations(sorted(g),j))
    return sorted(out)
def one(g,w,n,seen,edges):
    d=len(g);scores=val(g,w)
    groups=[subsets(z,w,n) for z in g]
    raw=[[s for s,_ in v] for v in groups]
    best=(0,0,0,(),())
    for i in range(d):
        for j in range(d):
            G=scores[i]-scores[j]
            if G<=0:continue
            # nearest Y to X−G/2, modulo integer half-target.
            for x,X in groups[i]:
                pos=bisect.bisect_left(raw[j],x-G*.5)
                for at in range(max(0,pos-2),min(len(groups[j]),pos+2)):
                    y,Y=groups[j][at]
                    if len(g[i])==len(X) and not Y or len(g[j])==len(Y) and not X:continue
                    T=x-y
                    gain=T*(G-T)
                    if gain>best[0]:
                        best=(gain,i,j,X,Y)
    gain,i,j,X,Y=best
    knownT,knownC,knownG=0,0,0
    def proven(a,b):
        if not b:return bool(a)
        t=tuple(sorted(a));s=tuple(sorted(b))
        if (t,s) in seen:return seen[t,s]=='>' if isinstance(seen[t,s],str) else seen[t,s]>0
        if len(t)==len(s)==1:return s[0] in edges[t[0]]
        return False
    if gain>0:
        knownT=proven(X,Y);knownC=proven(g[i].difference(X),g[j].difference(Y));knownG=proven(g[i],g[j])
        g[i].difference_update(X);g[j].difference_update(Y)
        g[i].update(Y);g[j].update(X)
    return gain,len(X)+len(Y),knownT,knownC,knownG
if a.out.exists():
    found={r['file'] for r in csv.DictReader(a.out.open())}
else:found=set()
with a.out.open('a') as f:
    out=None
    for r in csv.DictReader(a.metadata.open()):
        n,d,q=(int(r[k]) for k in ('N','D','Q'))
        if not 3<=d<=7 or not 3*n<=q<10*n or r['file'] in found:continue
        data=(a.inputs/(r['file']+'.txt')).read_bytes();assert hashlib.sha256(data).hexdigest()==r['input_sha256']
        _,tail=data.decode().split('\n',1);w=list(map(int,tail.split()));assert len(w)==n
        raw,err,elapsed=official(a.official.resolve(),a.solver.resolve(),data)
        judged=replay(data,raw)
        score=int(re.search(rb'(?m)^Score = (\d+)',err)[1]);assert judged['absolute']==score
        lines=[list(map(int,t.split())) for t in raw.decode().splitlines() if not t.startswith('#')]
        where=lines[-1]
        seen={};edges=[{i} for i in range(n)]
        for line in lines[:-1]:
            x,y,*xs=line; T=tuple(sorted(xs[:x]));S=tuple(sorted(xs[x:]));assert len(S)==y
            s=sum(w[i] for i in T)-sum(w[j] for j in S);s=(s>0)-(s<0)
            seen[T,S]=s;seen[S,T]=-s
            if x==y==1:
                if s>=0:edges[T[0]].add(S[0])
                if s<=0:edges[S[0]].add(T[0])
        for k in range(n):
            for i in range(n):
                if k in edges[i]:edges[i].update(edges[k])
        groups=[{i for i in range(n) if where[i]==j} for j in range(d)]
        outrow=dict(r);outrow['score']=score
        assert absolute(groups,w)==score
        for k in (1,2,3):
            g=[set(z) for z in groups]
            for it in range(a.steps):
                gain,parts,t,c,b=one(g,w,k,seen,edges)
                if it==0:
                    outrow[f'k{k}-first']=absolute(g,w)
                    outrow[f'k{k}-parts']=parts
                    outrow[f'k{k}-proofT']=int(t)
                    outrow[f'k{k}-proofC']=int(c)
                    outrow[f'k{k}-proofG']=int(b)
                if not gain:break
            outrow[f'k{k}-final']=absolute(g,w)
        if out is None:
            out=csv.DictWriter(f,fieldnames=list(outrow),lineterminator='\n')
            if not found:out.writeheader()
        out.writerow(outrow);f.flush()
        if len(found)%8==0:print('oracle',r['file'],outrow['score'],outrow['k1-first'],outrow['k2-first'],outrow['k3-first'],flush=True)
        found.add(r['file'])
