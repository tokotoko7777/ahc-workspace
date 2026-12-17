#!/usr/bin/env python3
"""AHC061: replay-only articulation lock opportunity audit. No new dialogues."""
import argparse, collections, csv, gzip, hashlib, itertools, json, math, random, re
from dataclasses import dataclass
from fractions import Fraction
from pathlib import Path

LAYERS=tuple(itertools.product((2,4,8),(1,5)))
ARMS=('old','strong')
FIRST,LAST=11,90

@dataclass(frozen=True)
class State:
    owner:tuple
    level:tuple
    pos:tuple

def adjacent(n):
    return tuple(tuple((r+dy)*n+c+dx for dy,dx in ((-1,0),(1,0),(0,-1),(0,1))
                      if 0<=r+dy<n and 0<=c+dx<n) for r in range(n) for c in range(n))

def connected(A,S,x):
    if x not in S:return set()
    q=[x];seen={x}
    for v in q:
        for y in A[v]:
            if y in S and y not in seen:seen.add(y);q.append(y)
    return seen

def owned(S,m):
    own=[set() for _ in range(m)]
    for i,p in enumerate(S.owner):
        if p>=0:own[p].add(i)
    return own

def available(A,S,own):
    m=len(S.pos)
    roots=[connected(A,own[p],S.pos[p]) for p in range(m)]
    assert all(roots)
    occ=set(S.pos)
    legal=[(r | {j for i in r for j in A[i]})-(occ-{S.pos[p]}) for p,r in enumerate(roots)]
    return legal,roots

def score(V,S):
    q=[0]*len(S.pos)
    for i,p in enumerate(S.owner):
        if p>=0:q[p]+=V[i]*S.level[i]
    top=max(q[1:]);assert top>0
    return math.floor(1e5*math.log2(1+q[0]/top)+.5),q[0],top,q

def simulate(S,U,request,legal):
    assert len(request)==len(S.pos) and all(x in legal[p] for p,x in enumerate(request))
    M=len(request)
    hits=collections.defaultdict(list)
    for p,x in enumerate(request):hits[x].append(p)
    own=list(S.owner);lev=list(S.level);pos=list(S.pos)
    for x,r in hits.items():
        previous=S.owner[x]
        if len(r)>1 and previous not in r:continue
        p=r[0] if len(r)==1 else previous
        if previous==p:
            lev[x]=min(U,S.level[x]+1)
        elif S.level[x]<2:
            own[x]=p;lev[x]=1
        else:
            lev[x]=S.level[x]-1;continue
        pos[p]=x
    assert len(set(pos))==M and all(own[x]==p for p,x in enumerate(pos))
    return State(tuple(own),tuple(lev),tuple(pos))

def reference_legal(A,S,p):
    # Independent legal calculation: repeated global relaxation rather than queue.
    reach={S.pos[p]}
    while True:
        nxt=reach|{i for i,q in enumerate(S.owner) if q==p and any(j in reach for j in A[i])}
        if nxt==reach:break
        reach=nxt
    return {i for i in range(len(A)) if (i in reach or any(j in reach for j in A[i]))
            and not any(i==x for q,x in enumerate(S.pos) if q!=p)}

def reference_sim(S,U,rr):
    # Independent per-player survival procedure, followed by a separate board update.
    own,lev,pos=map(list,(S.owner,S.level,S.pos))
    m=len(rr)
    alive=[sum(x==y for y in rr)==1 or S.owner[x]==p for p,x in enumerate(rr)]
    attack=[0]*len(own)
    for p in range(m):
        if alive[p]:
            x=rr[p]
            if S.owner[x]==p:
                lev[x]=min(U,S.level[x]+1);pos[p]=x
            elif S.level[x]<=1:
                lev[x]=1;own[x]=p;pos[p]=x
            else:attack[x]+=1
    for i,h in enumerate(attack):
        if h:
            assert h==1
            lev[i]-=h
    return State(tuple(own),tuple(lev),tuple(pos))

def distances(A,own,R,block):
    n=len(A);INF=n+1
    d=[INF]*n;d[R]=0
    q=collections.deque([R])
    while q:
        i=q.popleft();x=d[i]
        for j in A[i]:
            if j==block:continue
            w=int(j not in own)
            if x+w<d[j]:
                d[j]=x+w
                if w:q.append(j)
                else:q.appendleft(j)
    return d

def shadow_brute(A,O,r,B):
    # Fully enumerate sets of new vertices, independent of weights or queue order.
    ds=[len(A)+1]*len(A)
    vs=[x for x in range(len(A)) if x not in O and x!=B]
    for k in range(len(vs)+1):
        for add in itertools.combinations(vs,k):
            for v in connected(A,O|set(add),r):
                if k<ds[v]:ds[v]=k
    return ds

def profile(A,V,S,q,g):
    assert S.pos[0]==g and S.owner[g]==0 and q>0
    O={i for i,p in enumerate(S.owner) if p==q}
    assert g not in O and S.pos[q] in O
    R=S.pos[q]
    C=connected(A,O,R)
    PRE=connected(A,O|{g},R)
    rest=PRE-C-{g}
    # Call both distances on the same graph and the same schedule even if diff is empty.
    pin=distances(A,O,R,g)
    free=distances(A,O,R,-1)
    islands=[]
    while rest:
        a=min(rest)
        part=connected(A,rest,a);rest-=part
        dp=min(pin[x] for x in part);df=min(free[x] for x in part)
        assert dp>=df==1
        islands.append(dict(n=len(part),valuation=sum(V[x]*S.level[x] for x in part),pin=dp,free=df,
                            cells=sorted(part)))
    return islands

def make_state(n,groups,positions,levels=None):
    own=[-1]*(n*n);L=[0]*(n*n)
    for p,O in enumerate(groups):
        for x in O:
            assert own[x]<0
            own[x]=p;L[x]=1 if levels is None else levels.get(x,1)
    assert all(own[x]==p for p,x in enumerate(positions))
    return State(tuple(own),tuple(L),tuple(positions))

def unit():
    A=adjacent(4)
    g=5;V=[1000]*16;U=3
    pre=make_state(4,([1],[4,5,6,7],[9]),[1,4,9])
    legal,roots=available(A,pre,owned(pre,3))
    modes={'recapture_defends':(5,5,5),'empty_winner_when_owner_absent':(5,4,5),
           'rival_can_jump_before_split':(5,7,9),'gate_lock':(5,4,9)}
    stage={}
    for label,rr in modes.items():
        h=simulate(pre,U,rr,legal)
        assert h==reference_sim(pre,U,rr)
        stage[label]=list(h.pos)+[h.owner[g],h.level[g]]
    assert stage['recapture_defends']==[1,5,9,1,2]
    assert stage['empty_winner_when_owner_absent']==[1,4,9,1,1]
    assert stage['rival_can_jump_before_split']==[5,7,9,0,1]
    assert stage['gate_lock']==[5,4,9,0,1]
    h=simulate(pre,U,modes['gate_lock'],legal)
    j=simulate(pre,U,modes['rival_can_jump_before_split'],legal)
    pi=profile(A,V,h,1,g)
    assert pi[0]['cells']==[6,7] and pi[0]['pin']==3
    pj=profile(A,V,j,1,g)
    assert pj[0]['cells']==[4] and pj[0]['pin']==3
    chance=[{h}];entry=[]
    for k in range(1,4):
        nxt=set()
        for K in chance[-1]:
            L,_=available(A,K,owned(K,3))
            assert g in L[0] and g not in L[1] and g not in L[2]
            for b,c in itertools.product(L[1],L[2]):
                a=(g,b,c)
                u=simulate(K,U,a,L)
                assert u==reference_sim(K,U,a)
                nxt.add(u)
        chance.append(nxt)
        hit=sum(bool(connected(A,{x for x,p in enumerate(z.owner) if p==1},z.pos[1])&{6,7}) for z in nxt)
        entry.append([len(nxt),hit])
    assert entry[0][1]==entry[1][1]==0 and entry[2][1]>0
    rng=random.Random(61037229)
    distances_checked=0
    A3=adjacent(3)
    for _ in range(500):
        own={v for v in range(9) if rng.randrange(2)}
        root=rng.randrange(9);own.add(root)
        block=next((i for i in range(9) if i not in own),None)
        assert shadow_brute(A3,own,root,block)==distances(A3,own,root,-1 if block is None else block)
        distances_checked+=9
    requests=0;legals=0
    for _ in range(1000):
        m=rng.randint(2,4);u=rng.randint(1,5)
        pos=tuple(rng.sample(range(16),m))
        O=[rng.randrange(-1,m) for _ in A]
        for p,v in enumerate(pos):O[v]=p
        L=tuple(0 if p<0 else rng.randint(1,u) for p in O)
        S=State(tuple(O),L,pos)
        l,r=available(A,S,owned(S,m))
        for p in range(m):
            assert l[p]==reference_legal(A,S,p);legals+=1
        for rr in itertools.product(*(sorted(x) for x in l)):
            assert simulate(S,u,rr,l)==reference_sim(S,u,rr)
            requests+=1
    return dict(test_contested=stage,locked_island=pi,jumping_before_split=pj,all_replies_through3=entry,
                brute_distance_labels=distances_checked,legal_sets=legals,simultaneous_request_vectors=requests)

def read_public(path):
    with path.open('rb') as f:
        header=f.readline();n,m,t,u=map(int,header.split())
        assert (n,t)==(10,100)
        a=[f.readline() for _ in range(n)]
        b=[f.readline() for _ in range(m)]
    V=tuple(int(z) for z in b''.join(a).split())
    pos=[sum(q*k for q,k in zip((n,1),map(int,v.split()))) for v in b]
    assert len(V)==n*n and sum(V)==1000*n*n
    return n,m,u,V,make_state(n,([{v} for v in pos]),pos),hashlib.sha256(header+b''.join(a+b)).hexdigest()

def rehash(data):
    return hashlib.sha256(data).hexdigest()

def trial(root,meta,score_record,official_root,verbose=False):
    f=meta['file'];arm=score_record['arm']
    n,M,U,V,S,public_sha=read_public(official_root/'in'/f'{f}.txt')
    assert (int(meta['M']),int(meta['U']))==(M,U)
    assert str(meta['seed'])==str(score_record['seed'])
    lp=root/'runs/baseline'/f'{f}-{arm}-{score_record["rep"]}.log.gz'
    raw=lp.read_bytes()
    lines=re.findall(rb'^Turn (.+)$',gzip.decompress(raw),re.M)
    turns=[list(map(int,l.split())) for l in lines]
    assert len(turns)==100 and rehash(repr(turns).encode())==score_record['moves']
    A=adjacent(n)
    summary=collections.Counter()
    opportunity=[]
    end_best=None
    for t,rr in enumerate(turns,1):
        own=owned(S,M)
        l,roots=available(A,S,own)
        after=simulate(S,U,rr,l)
        assert after==reference_sim(S,U,rr)
        summary['logged_turns']+=1
        if FIRST<=t<=LAST:
            summary['observed_window_turns']+=1
            pool=[]
            for x in sorted(l[0]):
                q=S.owner[x]
                if q<1 or S.level[x]!=1 or x not in roots[q]:continue
                if len(connected(A,own[q]-{x},S.pos[q]))+1<len(roots[q]):
                    pool.append((x,q))
            if pool:
                summary['structural_windows']+=1
                summary['known_articulation_actions']+=len(pool)
                summaries={}
                for x in sorted(l[0]):
                    req=[x]+rr[1:]
                    z=simulate(S,U,req,l)
                    assert z==reference_sim(S,U,req)
                    rawscore,a,b,v=score(V,z)
                    summaries[x]=(z,rawscore,a,b)
                    summary['common_actions']+=1
                def the_truth(x):
                    _,a,b,c=summaries[x]
                    return (a,Fraction(b,c),-x)
                direct=max(summaries,key=the_truth)
                best0=summaries[direct][1]
                mymove=rr[0]
                a0=summaries[mymove][1]
                gates=[]
                for x,q in pool:
                    z,v,_,_=summaries[x]
                    if z.pos[0]!=x or z.owner[x]!=0:
                        summary['contested_or_failed_articulation_actions']+=1
                        continue
                    summary['captured_articulation_actions']+=1
                    P=profile(A,V,z,q,x)
                    ordinary=score(V,z)[3]
                    assert ordinary[q]==sum(V[i]*z.level[i] for i,p in enumerate(z.owner) if p==q)
                    row=dict(cell=x,rival=q,immediate=v,opportunity_cost=best0-v,bank=[sum(p['valuation'] for p in P if p['pin']>=k) for k in (1,2,3)],islands=P,
                             pinned_rival_root=z.pos[q],own_score=ordinary[0],maximum_rival=max(ordinary[1:]),official_score_is_final=False)
                    if row['bank'][0]>0:summary['cut_state_changes']+=1
                    if row['bank'][1]>0:summary['robust_lock_one_turn_bridges']+=1
                    if row['bank'][2]>0:summary['robust_lock_two_turn_bridges']+=1
                    gates.append(row)
                if gates:
                    gt=max(gates,key=lambda r:(r['bank'][1],r['bank'][2],the_truth(r['cell'])))
                    if gt['bank'][1]>0:
                        summary['robust_lock_windows']+=1
                        summary['robust_lock_no_cost']+=gt['opportunity_cost']==0
                        summary['robust_lock_actual_played']+=gt['cell']==mymove
                        summary['direct_robust_lock_windows']+=any(v['cell']==direct and v['bank'][1]>0 for v in gates)
                        summary['robust_lock_cost']+=gt['opportunity_cost']
                        summary['robust_lock_bank']+=gt['bank'][1]
                        summary['best_gate_vs_actual']+=gt['immediate']-a0
                    opportunity.append(dict(turn=t,direct=direct,direct_score=best0,old_move=mymove,
                                            old_at_same_step=a0,candidates=gates,selected=gt))
        S=after
    final=score(V,S)[0]
    assert final==int(score_record['score'])
    return dict(file=f,M=M,U=U,seed=meta['seed'],arm=arm,public_sha256=public_sha,trace_sha256=score_record['moves'],
                packed_log_sha256=rehash(raw),archived_official=final,stats=dict(summary),detail=opportunity)

def correlate(pairs):
    if len(pairs)<2:return None
    n=len(pairs)
    x=sum(a for a,b in pairs)/n;y=sum(b for a,b in pairs)/n
    q=sum((a-x)**2 for a,b in pairs);r=sum((b-y)**2 for a,b in pairs)
    if not q or not r:return None
    return sum((a-x)*(b-y) for a,b in pairs)/math.sqrt(q*r)

def aggregate(rows):
    C=collections.defaultdict(collections.Counter)
    P=collections.defaultdict(list)
    Z=[]
    for r in rows:
        C[r['arm']].update(r['stats'])
        C['both'].update(r['stats'])
        for w in r['detail']:
            a=w['selected']
            if a['bank'][1]:
                P['both'].append((a['bank'][1],a['opportunity_cost']))
                P[r['arm']].append((a['bank'][1],a['opportunity_cost']))
                Z.append(dict(arm=r['arm'],file=r['file'],M=r['M'],U=r['U'],turn=w['turn'],old=w['old_move'],direct=w['direct'],direct_score=w['direct_score'],**a))
    return dict(counts=C,correlation={a:dict(n=len(P[a]),pearson=correlate(P[a]),paired_points=P[a]) for a in C},all_positive_lock_witnesses=Z)

def main():
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('root',type=Path)
    a.add_argument('--unit',action='store_true')
    a.add_argument('--detail',action='store_true')
    a.add_argument('--no-tape',action='store_true')
    p=a.parse_args()
    root=p.root.resolve()
    result={}
    if p.unit:result['synthetic']=unit()
    if not p.no_tape:
        src=root/'inputs/dev'
        score={(r['file'],r['arm']):r for r in csv.DictReader((root/'runs/baseline/cases.csv').open())
               if r['rep']=='0' and r['arm'] in ARMS}
        meta={ (int(x['M']),int(x['U'])):x for x in csv.DictReader((src/'meta.csv').open()) }
        assert len(meta)==21
        rows=[]
        for key in LAYERS:
            r=meta[key]
            for arm in ARMS:
                rows.append(trial(root,r,score[r['file'],arm],src))
        result['aggregate']=aggregate(rows)
        if not p.detail:
            for x in rows:x.pop('detail')
        result['traces']=rows
    assert result
    print(json.dumps(result,indent=2))
if __name__=='__main__':main()
