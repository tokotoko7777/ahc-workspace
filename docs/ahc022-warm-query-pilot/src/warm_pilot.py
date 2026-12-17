#!/usr/bin/env python3
import argparse,csv,functools,hashlib,itertools as it,json,math
from pathlib import Path

@functools.lru_cache(None)
def prob(t,s):
    def er(x): return .5*math.erfc(x)
    d=s*math.sqrt(2)
    p=[er((t-.5)/d)]
    for z in range(1,1000):
        a,b=(z-.5-t)/d,(z+.5-t)/d
        p.append(er(a)-er(b) if a>=0 else er(-b)-er(-a))
    p.append(er((999.5-t)/d))
    assert abs(math.fsum(p)-1)<1e-14
    return p

@functools.lru_cache(None)
def aff(a,b,s):
    return 1. if a==b else min(1.,math.fsum(math.sqrt(x*y) for x,y in zip(prob(a,s),prob(b,s),strict=True)))

def evaluate(temps,s,opts):
    a=[tuple(aff(min(p,q),max(p,q),s) for p,q in zip(x,y,strict=True))
       for x,y in it.combinations(temps,2)]
    ans={}
    for q in opts:
        b=[math.prod(row[k] for k in q)**2 for row in a]
        ans[q]=(math.fsum(b),max(b))
    return ans

def choose(scores,base):
    target=min(v[0] for v in scores.values())
    eps=1e-12*max(1.,scores[base][0])
    if target+eps>=scores[base][0]: return base
    return min((x for x,v in scores.items() if v[0]<=target+eps),
               key=lambda x:(len(set(x)-set(base)),x))

def sim(arms, t, S, N, name):
    import numpy as np
    from scipy.optimize import linear_sum_assignment
    T=np.array(t,dtype=np.int32); levels=np.unique(T); sig=np.searchsorted(levels,T)
    logp=np.log(np.maximum(1e-280,np.array([prob(int(x),S) for x in levels])))
    for seed in (22022157,22022158):
        rng=np.random.default_rng(np.random.SeedSequence([seed,int(name)]))
        wrong={k:[] for k in arms}
        for _ in range(128):
            pi=rng.permutation(N)
            z=np.clip(T[pi]+np.rint(rng.normal(0,S,T.shape)),0,1000).astype(np.int32)
            memo={}
            for key,q in arms.items():
                if q not in memo:
                    cost=np.zeros((N,N))
                    for j in q: cost-=logp[sig[:,j][None,:],z[:,j][:,None]]
                    rr,cc=linear_sum_assignment(cost)
                    memo[q]=int(np.count_nonzero(cc!=pi[rr]))
                wrong[key].append(memo[q])
        def wtl(k):
            d=np.array(wrong['real'])-np.array(wrong[k])
            return [int((d<0).sum()),int((d==0).sum()),int((d>0).sum())]
        yield dict(seed=seed,reps=128,total={k:sum(v) for k,v in wrong.items()},
                   real_vs_old=wtl('old'),real_vs_code=wtl('code'))

def main():
    p=argparse.ArgumentParser(description="Pure public layouts and artificial observations; no official judge inputs")
    p.add_argument('root',type=Path)
    p.add_argument('--simulate',action='store_true')
    a=p.parse_args(); q=a.root
    H=lambda b:hashlib.sha256(b).hexdigest()
    def rows(f):
        with f.open(newline='') as h:return list(csv.DictReader(h))
    prior={r['case']:r['sha256'] for r in rows(q/'repair-bounded-result/summary.csv')}
    for r in rows(q/'manifest.csv'):
        name=r['file']
        raw=(q/'public'/f'{name}.txt').read_bytes();assert H(raw)==r['public_sha256']
        lines=raw.splitlines();L,N,S=map(int,lines[0].split());assert len(lines)==N+1
        pos=[tuple(map(int,x.split())) for x in lines[1:]]
        raw=(q/'repair-code-output'/f'{name}.out').read_bytes();ls=raw.splitlines(keepends=True)
        l,n,s,b,d=map(int,ls[0].split());assert (L,N,S)==(l,n,s) and len(ls)==d+2+L
        assert H(b''.join(ls[:d+1]+ls[d+2:]))==prior[name]
        off=[tuple(map(int,x.split())) for x in ls[1:d+1]]
        code=list(map(int,ls[d+1].split()))
        board=[list(map(int,x.split())) for x in ls[d+2:]]
        t=[tuple(board[(y+dy)%L][(x+dx)%L] for dy,dx in off) for y,x in pos]
        binary=[tuple(500+(b if w>>k&1 else -b) for k in range(d)) for w in code]
        price=[10+abs(y)+abs(x) for y,x in off]
        k=9 if S>220 else 5
        old=tuple(range(k))
        edge=sorted(price)[k-1]
        lo=tuple(j for j,x in enumerate(price) if x<edge)
        eq=tuple(j for j,x in enumerate(price) if x==edge)
        f=[tuple(sorted(lo+z)) for z in it.combinations(eq,k-len(lo))]
        assert old in f and len(f)==(70 if k==9 else 1)
        assert all(len(z)==k and sum(price[j] for j in z)==sum(price[j] for j in old) for z in f)
        x,y=evaluate(t,S,f),evaluate(binary,S,f)
        arms={'old':old,'code':choose(y,old),'real':choose(x,old)}
        out=dict(case=name,S=S,N=N,choice=arms,num_candidates=len(f),price=sum(price[j] for j in old),
                 real_eval={z:x[j] for z,j in arms.items()})
        if a.simulate and len(f)>1: out['sim']=list(sim(arms,t,S,N,name))
        print(json.dumps(out,separators=(',',':')))

if __name__=='__main__':main()
