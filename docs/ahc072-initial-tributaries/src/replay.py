#!/usr/bin/env python3
"""Independent literal replay and path-boundary audit for shared relays."""
from dataclasses import dataclass

D={"U":(-1,0),"D":(1,0),"L":(0,-1),"R":(0,1)}

@dataclass(frozen=True)
class Grid:
    side:int
    colors:int
    floor:tuple
    nests:tuple
    initial:tuple

def board(text):
    n,k,*s=text.decode().split()
    n,k=int(n),int(k)
    assert len(s)==n and all(len(row)==n for row in s)
    cells="".join(s)
    assert all(c in ".#" or c.isascii() and c.isalpha() for c in cells)
    floor=tuple(x!="#" for x in cells)
    nests=tuple(ord(x)-65 if x.isupper() else -1 for x in cells)
    initial=tuple((ord(x)-97,) if x.islower() else () for x in cells)
    assert sorted(c for c in nests if c>=0)==list(range(k))
    assert all(0<=x<k for t in initial for x in t)
    return Grid(n,k,floor,nests,initial)

def decode(moves):
    tokens=moves.decode().split()
    assert len(tokens)%5==0 and len(tokens)//5<=100_000
    ans=[]
    for i,j,k,d,z in zip(tokens[::5],tokens[1::5],tokens[2::5],tokens[3::5],tokens[4::5],strict=True):
        ans.append((int(i),int(j),int(k),d,int(z)))
    return ans

def traced(b,moves):
    s=[list(x)for x in b.initial];homes=[0]*b.colors
    states=[(tuple(map(tuple,s)),tuple(homes))]
    edges=[]
    for i,j,k,d,length in moves:
        assert 0<=i<b.side and 0<=j<b.side and d in D
        src=i*b.side+j; dy,dx=D[d]
        assert b.floor[src] and 0<=k<len(s[src]) and 1<=length<=k+1
        for _ in range(length):
            i+=dy;j+=dx
            assert 0<=i<b.side and 0<=j<b.side and b.floor[i*b.side+j]
        dst=i*b.side+j
        move=s[src][k:]
        assert len(s[dst])+len(move)<=8
        s[src]=s[src][:k];s[dst].extend(move[::-1])
        for p in (src,dst):
            color=b.nests[p]
            while s[p] and s[p][-1]==color:
                homes[color]+=1;s[p].pop()
        states.append((tuple(map(tuple,s)),tuple(homes)))
        edges.append((src,dst,length,k,len(move)))
    return states,edges

def with_anchor(state,donor,relay):
    piles,homes=state
    if donor<0:return state
    assert donor!=relay and piles[donor]
    ans=list(piles); last=ans[donor][-1]
    ans[donor]=ans[donor][:-1];ans[relay]=ans[relay]+(last,)
    return tuple(ans),homes

def audit(b,orig,new,ot,nt,oe,ne,seasons,runs):
    assert ot[-1]==nt[-1] and not any(nt[-1][0])
    assert sum(nt[-1][1])==sum(map(len,b.initial))
    boosted=0;three=0
    for l,r,first,last,donor,station,mask in seasons:
        assert ot[l]==nt[first] and ot[r]==nt[last]
        same=[q for q in runs if l<=q[0] and q[1]<=r]
        assert same and same[0][0]==l and same[-1][1]==r
        if donor<0:
            assert station<0 and mask==0
        else:
            assert b.nests[donor]==b.nests[station]==-1
            old_tower=ot[l][0][station]
            assert len(old_tower)in (1,2) and ot[l][0][donor]
            assert ne[first][:2]==(donor,station) and ne[last-1][:2]==(station,donor)
            assert ne[first][-1]==ne[last-1][-1]==1
            assert all(donor not in (p,q) for p,q,_,_,_ in oe[l:r])
            for t,u in zip(same[:-1],same[1:],strict=True):
                assert all(station not in (p,q) for p,q,_,_,_ in oe[t[1]:u[0]])
            assert all(donor not in (p,q) for p,q,_,_,_ in ne[first+1:last-1])
            assert nt[first+1]==with_anchor(ot[l],donor,station)
            assert nt[last-1]==with_anchor(ot[r],donor,station)
            if mask==7:
                assert len(same)==3 and all(x[-1] for x in same)
                for before,after,a,z,_,_,_ in same:
                    assert any(v==station and leg==len(old_tower)+2 for v,_,leg,_,_ in ne[a:z])
                three+=1
        for before,after,a,z,u,v,helped in same:
            assert (u,v)==(donor,station) and nt[a]==with_anchor(ot[before],u,v)
            assert nt[z]==with_anchor(ot[after],u,v)
            if donor>=0 and helped:
                boosted+=any(p==station and l==len(ot[before][0][station])+2 for p,_,l,_,_ in ne[a:z])
    if not seasons:
        assert new==orig and not runs
    return boosted,three
