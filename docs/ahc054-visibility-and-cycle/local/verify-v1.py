#!/usr/bin/env python3
from collections import deque
from dataclasses import dataclass
def read_board(inp):
    lines=inp.splitlines()
    n,y,x=map(int,lines[0].split())
    assert 20<=n<=40
    return n,n//2,y*n+x,[c==46 for line in lines[1:n+1] for c in line]
def neighbors(n,v):
    y,x=divmod(v,n)
    for dy,dx in ((0,-1),(0,1),(1,0),(-1,0)):
        if 0<=y+dy<n and 0<=x+dx<n:yield (y+dy)*n+x+dx
def distance(n,a,b,board):
    ds={a:0};q=deque([a]);assert board[a] and board[b]
    while q:
        v=q.popleft()
        if v==b:return ds[v]
        for u in neighbors(n,v):
            if board[u] and u not in ds:ds[u]=ds[v]+1;q.append(u)
    return -1
def ray(n,pos,board,visible):
    y,x=divmod(pos,n);result={}
    for dy,dx in ((0,-1),(0,1),(1,0),(-1,0)):
        a,b=y+dy,x+dx
        while 0<=a<n and 0<=b<n:
            u=a*n+b;k=1 if board[u] else 2
            if not visible[u]:result[u]=k
            else:assert visible[u]==k
            if k==2:break
            a+=dy;b+=dx
    return result
@dataclass
class Turn:
    pos:int
    seen:dict
def transcript(b):
    rows=[]
    for r in b.splitlines():
        if not r.startswith(b'P '):continue
        a=r.split();idx,pos=map(int,a[1:3]);assert idx==len(rows)
        s=dict(tuple(map(int,c.split(b':'))) for c in a[3:])
        assert len(s)==len(a)-3
        rows.append(Turn(pos,s))
    return rows
def wall_commands(z,n):
    commands=[]
    for l in z.splitlines():
        x=list(map(int,l.split()));k=x[0]
        if k==-1:assert len(x)==1;commands.append(None)
        else:
            assert k>=0 and len(x)==2*k+1
            points=set()
            for y,v in zip(x[1::2],x[2::2],strict=True):
                assert 0<=y<n and 0<=v<n
                points.add(y*n+v)
            assert len(points)==k
            commands.append(points)
    return commands
def witness(z):
    stat={};certs={}
    for l in z.splitlines():
        if l.startswith(b'CERT '):
            x=l.split()
            t,v,U,L=map(int,x[1:5]);assert t not in certs
            assert set(x[5])<=set(b'01')
            certs[t]=(v,U,L,[c==49 for c in x[5]])
        if l.startswith(b'SIGHT '):
            stat=dict(zip('turns threatened no_cut no_bypass kept lower_gain cutover candidates first old_ray new_lb grew'.split(),
                          map(int,l.split()[1:]),strict=True))
    return certs,stat
def audit(inp,plan,actions,trace,certs,mode):
    n,s,g,original=read_board(inp);Z=n*n
    actions=wall_commands(actions,n); rows=transcript(trace)
    assert len(rows)>0
    known=[0]*Z;known[s]=1
    planted=set()
    seen_cert=0; maximum=0; ended=False
    for t,action in enumerate(rows):
        p=action.pos
        if t in certs:
            v,U,L,replacement=certs[t];seen_cert+=1
            assert p==v and len(replacement)==Z and known[g]==0
            old_rays=ray(n,p,plan,known)
            assert old_rays.get(g)==1
            yy,xx=divmod(p,n);gy,gx=divmod(g,n)
            assert U==abs(yy-gy)+abs(xx-gx)
            assert len(replacement)==Z and not ray(n,p,replacement,known).get(g)
            assert all(not x or original[u] and u not in planted for u,x in enumerate(replacement))
            assert all(not k or replacement[u]==(k==1) for u,k in enumerate(known))
            assert distance(n,s,g,replacement)>=0
            assert distance(n,p,g,replacement)==L>U
            # The previous pending plan would have completed by t+U;
            # its certified distance at the previous switch lower-bounds this.
            assert t+U>=maximum
            maximum=t+L
            plan=replacement
        expected=ray(n,p,plan,known)
        assert expected==action.seen,(mode,t,len(expected),len(action.seen))
        command=actions[t] if t<len(actions) else None
        if command is None:
            assert t>=len(actions) or t+1==len(actions)
            # From an explicit -1, all future virtual blockers were planted.
            assert ended or all(plan[v] or not original[v] or v in planted for v in range(Z))
            ended=True
        else:
            assert not ended
            need={v for v,k in expected.items() if k==2 and original[v] and v not in planted}
            assert need<=command
            assert all(not plan[u] and original[u] and not known[u] and u not in planted for u in command)
            planted.update(command)
        for v,k in expected.items():known[v]=k
    assert seen_cert==len(certs) and len(rows)>=maximum
    return rows,maximum
