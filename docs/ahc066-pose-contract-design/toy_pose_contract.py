#!/usr/bin/env python3
"""Toy-only design / independent exhaustive oracle. Reads no input or clocks."""
from collections import Counter, deque
from dataclasses import dataclass
from itertools import combinations, product

OPS = 'FLR'
STEPS = ((0,1),(1,0),(0,-1),(-1,0))  # E S W N

def demand(ok,msg):
    if not ok: raise AssertionError(msg)

def bond(x,y):
    return tuple(sorted((x,y)))

@dataclass(frozen=True)
class Board:
    h:int
    w:int
    walls:frozenset=frozenset()

def machine(b):
    # Production-style table, indexed by integer pose. Oracle below does not use it.
    u=4*b.h*b.w
    rows=[]
    for s in range(u):
        d=s%4
        r,c=divmod(s//4,b.w)
        dy,dx=STEPS[d]
        y,x=r+dy,c+dx
        f=(y*b.w+x)*4+d if (0<=y<b.h and 0<=x<b.w and bond((r,c),(y,x)) not in b.walls) else s
        rows.append({'F':f,'L':s-d+(d+3)%4,'R':s-d+(d+1)%4})
    return rows

def key(b,p):return 4*(p[0]*b.w+p[1])+p[2]

def walk_reference(b, initial, code):
    # Deliberately independent of machine(), product-BFS and stored table indices.
    y,x,heading=initial
    compass='ESWN'
    for button in code:
        if button=='F':
            d=compass[heading]
            candidate={'E':(y,x+1),'W':(y,x-1),'S':(y+1,x),'N':(y-1,x)}[d]
            a,c=candidate
            if 0<=a<b.h and 0<=c<b.w and tuple(sorted(((y,x),candidate))) not in b.walls:
                y,x=candidate
        elif button=='L':heading = 3 if heading==0 else heading-1
        elif button=='R':heading = 0 if heading==3 else heading+1
        else:raise AssertionError('pose walk accepts only F/L/R')
    return (y,x,heading)

def goal_test(b,starts,word):
    return tuple(walk_reference(b,p,word) for p in starts)

def exhaustive(b,starts,ends,upper):
    for n in range(upper+1):
        for w in product(OPS,repeat=n):
            v=''.join(w)
            if goal_test(b,starts,v)==ends:return v
    return None

def bfs(b,starts,ends,upper):
    table=machine(b)
    begin=tuple(key(b,p) for p in starts)
    goal=tuple(key(b,p) for p in ends)
    queue=deque([(begin,'')])
    seen={begin}
    while queue:
        a,w=queue.popleft()
        if a==goal:return w
        if len(w)==upper:continue
        for c in OPS:
            z=tuple(table[p][c] for p in a)
            if z not in seen:
                seen.add(z)
                queue.append((z,w+c))
    return None

def counterexample_add(b,starts,old):
    # Stable encounter order, duplicates excluded for endpoints only.
    starts=tuple(dict.fromkeys(starts))
    goal=goal_test(b,starts,old)
    live=list(range(min(2,len(starts))))
    rounds=[]
    while live:
        v=bfs(b,[starts[i] for i in live],[goal[i] for i in live],len(old)-1)
        if v is None:return None,rounds
        same=goal_test(b,starts,v)
        bad=next((i for i in range(len(starts)) if same[i]!=goal[i]),None)
        rounds.append((tuple(live),v,bad))
        if bad is None:return v,rounds
        demand(bad not in live,"relaxation failed")
        live.append(bad)
    return None,rounds

def pose_route(b,source,target,macro):
    # Unweighted shortest printed-letter path, with direct macro transition.
    q=deque([(source,'')]); seen={source}
    for_test=('F','L','R','P')
    while q:
        src,w=q.popleft()
        if src==target:return w
        for a in for_test:
            z=walk_reference(b,src,macro if a=='P' else a)
            if z not in seen:seen.add(z);q.append((z,w+a))
    return None

def replay(b,cmd,t_limit,with_ball):
    # Each recorded basic atom remembers its originating literal generation.
    # Copying a compiled P appends executed basic atoms, never a literal P token.
    pos=(0,0,0)
    balls={(3,0):0} if with_ball else {}
    hand=None
    reg=()
    buffer=None
    active=None; next_gen=0
    exp=0; stop=False
    occurrences=Counter()
    swaps=[]; plays=[]; starts=[]
    def act(atom):
        nonlocal pos,hand,exp,stop
        if exp==t_limit:
            stop=True
            return False
        c,owner=atom
        if c=='S':
            cell=pos[:2]
            incoming=balls.pop(cell,None)
            if hand is not None: balls[cell]=hand
            hand=incoming
            swaps.append(cell)
        else:
            pos=walk_reference(b,pos,c)
        exp+=1
        occurrences[owner]+=1
        if buffer is not None:buffer.append(atom)
        return True
    for c in cmd:
        if c=='M':
            if buffer is None:
                active=next_gen;next_gen+=1
                buffer=[];starts.append((active,pos))
            else:
                reg=tuple(buffer);buffer=None;active=None
        elif c=='P':
            s=pos; owners=set()
            for atom in reg:
                if not act(atom):break
                if atom[1] is not None:owners.add(atom[1])
            plays.append((s,pos,tuple(sorted(owners))))
        else: act((c,active))
        if stop:break
    return dict(printed=len(cmd),expanded=exp,end=pos,cut=stop,held=hand,solved=balls.get((3,2))==0,
                swaps=swaps,plays=plays,origins=occurrences,regs=starts)

def tests():
    motif=Board(3,3,frozenset((bond((0,0),(0,1)),bond((1,1),(1,2)))))
    starts=((0,0,0),(0,0,2),(0,1,0))
    old='FFRR'
    short,rounds=counterexample_add(motif,starts,old)
    demand(rounds==[((0,1),'LL',2),((0,1,2),'FLL',None)],"3x3 motif no longer matches")
    demand(short==exhaustive(motif,starts,goal_test(motif,starts,old),len(old)-1),"independent motif")
    demand(goal_test(motif,((0,0,1),),old)!=goal_test(motif,((0,0,1),),short),"off-contract state accidentally equal")
    # Stronger than a single non-subsequence representative: no deletion-only
    # short word at any length works on these three, despite a 5-to-3 rewrite.
    old2='LFRFL'
    alternative,refinement=counterexample_add(motif,starts,old2)
    demand(refinement==[((0,1),'LF',2),((0,1,2),'FLF',None)],"nondeletion refinement")
    target=goal_test(motif,starts,old2)
    demand(alternative==exhaustive(motif,starts,target,4),"nondeletion independent optimum")
    subsets={''.join(ch for i,ch in enumerate(old2) if mask>>i&1)
             for mask in range((1<<len(old2))-1)}
    demand(len(subsets)==26 and all(goal_test(motif,starts,u)!=target for u in subsets),
           "a shorter subsequence unexpectedly matches all origins")
    demand(goal_test(motif,((0,0,1),),old2)!=goal_test(motif,((0,0,1),),alternative),"nondeletion off-scope witness")
    full=Board(4,4)
    starts=((0,3,0),(1,2,0),(2,1,0))
    demand(counterexample_add(full,starts,'FFF')==('FF',[((0,1),'F',2),((0,1,2),'FF',None)]),"4x4 motif")
    prefix=lambda w:'FFFM'+w+'MRFRFRRPRFRFFRRPRFRFFFRRS'
    a=replay(full,prefix('FFF')+'FFS',37,True)
    f=replay(full,prefix('FF')+'FFS',37,True)
    r=replay(full,prefix('FF')+'PS',37,True)
    for z,keys,ops in [(a,35,37),(f,34,34),(r,33,34)]:
        demand((z['printed'],z['expanded'],z['solved'],z['swaps'])==
               (keys,ops,True,[(3,0),(3,2)]),"independent full replay")
    demand(a['origins'][0]==9 and f['origins'][0]==6 and r['origins'][0]==8,"expanded occurrence provenance")
    start=(3,0,0); goal=(3,2,0)
    demand(pose_route(full,start,goal,'FFF')=='FF' and pose_route(full,start,goal,'FF')=='P',"new P edge")
    bad=replay(full,prefix('FFF')+'PS',37,True)
    roomy=replay(full,prefix('FFF')+'PS',38,True)
    demand(bad['cut'] and not bad['solved'] and bad['swaps']==[(3,0)],"T truncation should drop final swap")
    demand(not roomy['cut'] and not roomy['solved'] and roomy['swaps'][-1]==(3,3),"wrong basket beyond T")
    nested=lambda w:'FFFM'+w+'MRFRFRRMPMRFFRFFFRRP'
    n0,n1=(replay(full,nested(w),60,False) for w in ('FFF','FF'))
    demand(n0['plays'][0][:2]==n1['plays'][0][:2] and n0['plays'][1][:2]!=n1['plays'][1][:2],"descendant counterexample")
    demand(n0['plays'][1][2]==(0,) and n1['plays'][1][2]==(0,) and n0['origins'][0]==9 and n1['origins'][0]==6,
           "compiled P must retain ancestor provenance")

    # Independent tiny-corpus plan, not based on official seeds or large data.
    # A 2x2 circuit stays connected with no wall or any single wall removed.
    c=((0,0),(0,1),(1,0),(1,1))
    sides=(bond(c[0],c[1]),bond(c[0],c[2]),bond(c[1],c[3]),bond(c[2],c[3]))
    cutsets=[frozenset()]+[frozenset({x}) for x in sides]
    special=((0,0,0),(0,1,2),(1,1,3),(1,0,1))
    oblig_sets=((0,),(1,),(0,2),(1,3),(0,1),(0,1,2),(1,2,3))
    source_words=[''.join(x) for length in range(5) for x in product(OPS,repeat=length)]
    comparisons=0
    for walls in cutsets:
        b=Board(2,2,walls)
        for sl in oblig_sets:
            u=tuple(special[i] for i in sl)
            oracle={}
            for word in source_words:
                oracle.setdefault(goal_test(b,u,word),word)
            for word in source_words:
                goal=goal_test(b,u,word)
                got=bfs(b,u,goal,4)
                demand(got==oracle[goal],"product disagreed with independent word enumeration")
                comparisons+=1
    print('Toy assertions only',comparisons,'independent endpoint comparisons; no contest data or timing')

if __name__=='__main__':tests()
