#!/usr/bin/env python3
"""Redundant exhaustive primitive-action reference for a bounded 2-ball window."""
import argparse
from collections import Counter
import json
from pathlib import Path
import random
import subprocess

DIRECTIONS=((0,1),(1,0),(0,-1),(-1,0))


def synthetic(rand,n):
    vv={tuple(sorted(((u,v),(u,v+1)))) for u in range(n) for v in range(n-1)}
    hh={tuple(sorted(((u,v),(u+1,v)))) for u in range(n-1) for v in range(n)}
    open_edges=vv|hh;extra=sorted(open_edges);rand.shuffle(extra)
    for e in extra[:n]:
        seen={(0,0)};q=[(0,0)]
        trial=open_edges-{e}
        for r,c in q:
            for a,b in DIRECTIONS:
                d=(r+a,c+b)
                if tuple(sorted(((r,c),d))) in trial and d not in seen:
                    seen.add(d);q.append(d)
        if len(seen)==n*n:open_edges=trial
    V=[[f'{int(((r,c),(r,c+1)) not in open_edges)}' for c in range(n-1)] for r in range(n)]
    H=[[f'{int(((r,c),(r+1,c)) not in open_edges)}' for c in range(n)] for r in range(n-1)]
    lines=[f'{n} 0 150']+[''.join(a) for a in V+H]
    return open_edges,('\n'.join(lines)+'\n').encode()


def brute(n,edges,case,first):
    start,end,*tail=case
    src=(tail[0],tail[1]);dst=(tail[2],tail[3]);cap,keybudget,word=tail[4:]
    # "cap" is buttons, "keybudget" here is expanded basic operations.
    def move(pos,v):
        r,c,d=pos
        if v=='R':return r,c,(d+1)%4
        if v=='L':return r,c,(d-1)%4
        a,b=DIRECTIONS[d];q=(r+a,c+b)
        if tuple(sorted(((r,c),q))) in edges:return *q,d
        return pos
    def decode(p):return p//4//n,p//4%n,p%4
    start=decode(start);end=decode(end)
    cur={(start,src):0}
    for t in range(cap):
        new={}
        for (pos,ball),steps in cur.items():
            if steps>=keybudget:continue
            for letter in ("F","R","L","P","S"):
                if letter=='S':
                    cell=pos[0]*n+pos[1]
                    if cell not in src+dst:continue
                    val=list(ball);hand=-1;floor=-1
                    for i,b in enumerate(ball):
                        if b==-1:hand=i
                        if b==cell:floor=i
                    if hand==floor==-1:continue
                    if first>=0:
                        if hand>=0 and (floor>=0 or cell!=dst[hand]):continue
                        if hand<0 and (floor<0 or cell!=src[floor] or (floor!=first and ball[first]!=dst[first])):continue
                    if floor!=-1:val[floor]=-1
                    if hand!=-1:val[hand]=cell
                    adv=(pos,tuple(val));cost=steps+1
                else:
                    text=word if letter=='P' else letter
                    if not text:continue
                    x=pos
                    for o in text:x=move(x,o)
                    adv=(x,ball);cost=steps+len(text)
                if cost<=keybudget and cost<new.get(adv,10**9):new[adv]=cost
        if (end,dst) in new:return t+1,new[end,dst]
        cur=new
    return -1,-1


def suite(binary,num):
    rand=random.Random(66032026)
    stats=Counter()
    for i in range(num):
        n=3+rand.randrange(2)
        E,infile=synthetic(rand,n)
        lines=[]
        cases=[]
        for j in range(4):
            endpoints=[rand.randrange(4*n*n),rand.randrange(4*n*n)]
            cells=rand.sample(range(n*n),4)
            # Mix loose and tight expansion caps; swap is not a relaxation of the budget.
            cap=12+rand.randrange(15)
            exp=cap+rand.randrange(-6,16)
            word=rand.choice(('', 'RRFF', 'FLFFR', 'RFFL', 'FFFR', 'FFFF', 'F', 'LL'))
            case=[*endpoints,*cells,cap,exp,word]
            lines.append(' '.join(str(v) if v!='' else '-' for v in case))
            cases.append(case)
        b=infile+('4\n'+'\n'.join(lines)+'\n').encode()
        lines=None if binary is None else [json.loads(s) for s in subprocess.run(
            [str(binary)],input=b,capture_output=True,check=True).stdout.decode().splitlines()]
        for j in range(4):
            want=[brute(n,E,cases[j],order) for order in (0,1,-1)]
            stats['windows']+=1
            for k,w in enumerate(want):
                stats['reachable_arm_values']+=w[0]>=0
                if lines is not None:
                    d=lines[j]['direct'][k] if k<2 else lines[j]['swap']
                    assert (d['keys'],d['expanded'])==w,(i,j,k,w,d,cases[j])
                    stats['checked_arm_values']+=1
            x=min((z for z in want[:2] if z[0]>=0),default=(10**8,0))
            if want[2][0]>=0:
                stats['strict_swap_keys']+=(want[2][0]<x[0] and x[0]<10**8)
                stats['direct_impossible_swap_feasible']+=x[0]==10**8
    return dict(stats)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--binary',type=Path)
    p.add_argument('--grids',type=int,default=28)
    a=p.parse_args()
    print(json.dumps(suite(a.binary.resolve() if a.binary else None,a.grids)))
