#!/usr/bin/env python3
"""Physical and inventory obstructions of the old surviving-error events only."""
import argparse, collections, csv, json
from pathlib import Path
from judge import unpack,replay
from run_two_meal63 import baseline

DIRS = [(-1,0),(1,0),(0,-1),(0,1)]
def one(data,output):
    n,m,C,goal,f0=unpack(data)
    ev,hist=replay(data,output,True)
    hist=[([4*n,3*n,2*n,n,0],[1]*5,f0)]+hist
    live=[]
    for t,(b,c,f) in enumerate(hist[:-1]):
        nb,nc,nf=hist[t+1]
        if len(nc)==len(c)+1:
            live.append((t,len(c),nc[-1],goal[len(c)]))
        elif len(nc)<len(c):
            live=[x for x in live if x[1]<len(nc)]
    assert [x[2] for x in live]==hist[-1][1][5:]
    adj=[[] for _ in f0]
    for x in range(n*n):
        r,c=divmod(x,n)
        adj[x]=[(r+a)*n+c+b for a,b in DIRS if 0<=r+a<n and 0<=c+b<n]
    def static(b,f,w,body,food):
        h=b[0]
        q=collections.deque([h])
        seen={h}
        walls=set(b[:-1]) if body else set()
        while q:
            u=q.popleft()
            for v in adj[u]:
                if v in seen or v in walls or (u==h and v==b[1]): continue
                seen.add(v)
                if f[v]==w: return True
                if not food or not f[v]: q.append(v)
        return False
    def exact8(b,f,w):
        wave=[tuple(b)]
        seen=set(wave)
        for _ in range(8):
            nxt=[]
            for cur in wave:
                for v in adj[cur[0]]:
                    if v==cur[1]: continue
                    if f[v]:
                        if f[v]==w and v not in cur: return True
                        continue
                    # Original last and penultimate are allowed; latter touches new tail only.
                    if v in cur[:-2]: continue
                    nb=(v,)+cur[:-1]
                    if nb not in seen:
                        seen.add(nb)
                        nxt.append(nb)
            if not nxt: break
            wave=nxt
        return False
    counter=collections.Counter(ev)
    debt=[0]*(C+1)
    for t,k,x,w in live:
        debt[x]+=1;debt[w]-=1
        counter['peak_inventory_excess']=max(counter['peak_inventory_excess'],sum(max(0,z) for z in debt))
        if x==w: continue
        b,_,f=hist[t]
        counter['late_error']+=int(k>=(m+5)//2)
        if w not in f:
            counter['zero_desired_inventory']+=1
            continue
        counter['singleton_desired_inventory']+=int(f.count(w)==1)
        a=static(b,f,w,True,True)
        g=static(b,f,w,False,True)
        e=static(b,f,w,True,False)
        counter[f'static_flags_{int(a)}{int(g)}{int(e)}']+=1
        counter['correct_without_other_food_or_cut_within_8']+=int(exact8(b,f,w))
    counter['final_inventory_excess']=sum(max(0,z) for z in debt)
    assert counter['error']==counter['zero_desired_inventory']+sum(v for k,v in counter.items() if k.startswith('static_flags_'))
    return counter

def main():
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('root',type=Path)
    args=a.parse_args()
    sums=collections.defaultdict(collections.Counter)
    counts=[]
    for r,I,O in baseline(args.root.resolve(),all_cases=True):
        s=one(I.read_bytes(),O.read_bytes())
        sums[r['cohort']].update(s)
        counts.append(dict(case=r['cohort']+'.'+r['case'],seed=r['seed'],**s))
    print(json.dumps(dict(total=sums,case=counts),indent=2))
if __name__=='__main__': main()
