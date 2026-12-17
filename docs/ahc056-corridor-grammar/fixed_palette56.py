from tile_trace56 import *

def pack_colors(case,source,trace):
    C,Q,init,R=source
    m=[0]*C
    for i,j in R:m[i]|=1<<j
    g=[set() for _ in range(C)]
    for i in range(C):
        for j in range(i):
            if m[i]&m[j]:g[i].add(j);g[j].add(i)
    fill=[-1]*C
    conflict=[0]*C
    avail=set(range(C))
    groups=0
    while avail:
        v=max(avail,key=lambda i:(conflict[i].bit_count(),len(g[i]),m[i].bit_count(),-i))
        avail.remove(v)
        low=(~conflict[v])&-(~conflict[v])
        f=low.bit_length()-1
        fill[v]=f;groups=max(groups,f+1)
        for u in g[v]:
            if u in avail:conflict[u]|=1<<f
    assert groups<=C and min(fill)>=0
    new={}
    for (c,q),(a,s,d) in R.items():
        a0=fill[c],q
        assert a0 not in new   # disjoint per color's set of state keys
        new[a0]=(fill[a],s,d)
    r=(groups,Q,[fill[i] for i in init],new)
    again=run(case,r)
    assert [(r[0],r[1],r[-1]) for r in again]==[(r[0],r[1],r[-1]) for r in trace]
    need=max(sum(bool(x>>q&1) for x in m) for q in range(Q))
    assert groups>=need
    return groups,need

def temporal_compile(case, trace, tiles, types, Q, policy, style,ch=None):
    # Dynamic symbols and static tile symbols are disjoint. All inputs in
    # rules below are unique (dynamic by packing per q, static by table).
    n,K,T,goals,G=case
    m=len(trace); ct=len(types)
    if ch is None:ch=tuple(range(ct))
    assert len(ch)==ct
    reverse=collections.defaultdict(list)
    exact=collections.defaultdict(list)
    free=collections.defaultdict(list)
    dyn=[]
    counts=[0]*Q
    needed=[-1]*(n*n)
    nxt=0
    road=[-1]*Q
    stat={}
    hits=0
    boundaries=0
    reusable_blocks=0
    forced_skips=0
    p0=trace[0][0]
    if 0 in tiles:return None
    if not tiles:policy="none"
    canonical=(policy=="canonical")
    late=(policy=="late")
    direct=(policy=="direct")
    if tiles and Q<4:return None
    assert policy in ("none","canonical","late","direct")
    if late:assert types==[(0,1,2,3)]
    def allowed(s,i):
        if not i or (i-1) not in tiles:return True
        d=trace[i-1][-1]
        if canonical:return s==d
        if late:
            return (s>=4 or s==d) and road[s] in (-1,d)
        return True
    def add_bound(j,color):
        r=dyn[j]
        assert r[2]<0 and color>=0
        r[2]=color
        exact[color,r[3],r[4]].append(j)
    def look(i,q,c):
        z=i-1
        # Find the preceding dynamic step through a whole macro run, so the
        # relevant incoming normal rule's output state can still be steered.
        while z>=0 and z in tiles:z-=1
        if z<0:return 0
        u=trace[z][0]
        want=c if u==trace[i][0] else needed[u]
        d=trace[z][-1]
        if want<0:return 2 if reverse[q,d] else 0
        if exact[want,q,d]:return 3
        return 1 if any(dyn[j][2]<0 for j in free[q,d]) else 0
    for i in range(m-1,-1,-1):
        p,r,c,s,a,q,d=trace[i]
        if i in tiles:
            assert i
            enter=trace[i-1][-1]
            tile=tiles[i]
            assert types[tile][enter]==d
            if direct:
                qi=qout=nxt
                assert needed[p] in (-1,ch[tile])
            elif canonical:
                qi=enter
                if i+1<m and nxt!=d:return None
                qout=d
            else:
                assert late and enter==d
                if i+1==m:nxt=d
                qi=qout=nxt
                if not (qi>=4 or qi==d):return None
                if road[qi]==-1:road[qi]=d
                if road[qi]!=d:return None
            z=(ch[tile],qout,d)
            if (tile,qi) in stat:assert stat[tile,qi]==z
            else:stat[tile,qi]=z;reusable_blocks+=1
            needed[p]=tile
            nxt=qi
            continue
        if i and (i-1) in tiles:boundaries+=1
        out=needed[p]
        d=int(d);target=(nxt,d)
        if out>=0:
            el=[j for j in exact[out,nxt,d] if allowed(dyn[j][1],i)]
            fr=[j for j in free[target] if dyn[j][2]<0 and allowed(dyn[j][1],i)]
            known=el+fr
        else:
            known=[j for j in reverse[target] if allowed(dyn[j][1],i)]
        if known:
            if style==0:
                j=max(known,key=lambda j:(4*look(i,dyn[j][1],dyn[j][0])+(dyn[j][2]>=0),-j))
            else:
                j=max(known,key=lambda j:(look(i,dyn[j][1],dyn[j][0]),-counts[dyn[j][1]],-j))
            if out>=0 and dyn[j][2]<0:add_bound(j,out)
            needed[p]=dyn[j][0];nxt=dyn[j][1];hits+=1
            continue
        possible=[s for s in range(Q) if allowed(s,i)]
        if not possible:return None
        v0=min(counts[s] for s in possible)
        qopt=[]
        for s in possible:
            over=counts[s]-v0
            if over>2:continue
            now=look(i,s,ct+counts[s])
            # Same regular reuse heuristic in all arms, with the structural
            # admissibility filter as the only change in the late arm.
            val=now*4-(4 if style==0 else 6)*over+(s==nxt)
            qopt.append((val,-counts[s],-s))
        s=-max(qopt)[2]
        c=ct+counts[s]
        j=len(dyn)
        dyn.append([c,s,-1,nxt,d]);counts[s]+=1
        reverse[target].append(j)
        if out>=0:add_bound(j,out)
        else:free[target].append(j)
        needed[p]=c;nxt=s
    init=[ct if x<0 else x for x in needed]
    C=ct+max(1,max(counts))
    qm=list(range(Q));qm[nxt],qm[0]=qm[0],qm[nxt]
    R={}
    for c,s,a,z,d in dyn:
        assert (c,qm[s]) not in R
        R[c,qm[s]]=(ct if a<0 else a,qm[z],d)
    for (c,s),(a,z,d) in stat.items():
        assert (c,qm[s]) not in R
        R[c,qm[s]]=(a,qm[z],d)
    prog=(C,Q,init,R)
    again=run(case,prog)
    assert [(r[0],r[1],r[-1]) for r in again]==[(r[0],r[1],r[-1]) for r in trace]
    compact,lower=pack_colors(case,prog,trace)
    return dict(C=compact,Q=Q,cost=compact+Q,rawC=C,rawcost=C+Q,pack_color_lower=lower,
                rules=len(R),hits=hits,forced_boundaries=boundaries,
                tile_keys=reusable_blocks,road_states=sum(d>=0 for d in road))


def tails(trace):
    seq=collections.defaultdict(list)
    for k,(i,j,c,s,a,q,d) in enumerate(trace):seq[i].append((k,d))
    full=collections.defaultdict(set)
    last=collections.defaultdict(set)
    static=collections.defaultdict(set)
    for v,a in seq.items():
        e,d=a[-1]
        if e!=0:last[d].add(e)
        for k,z in reversed(a):
            if z!=d:break
            if k:full[d].add(k)
        if all(z==d for k,z in a):
            for k,z in a:
                if k:static[d].add(k)
    rank=sorted(range(4),key=lambda d:(-len(full[d]),d))
    ready={}
    for K in (1,2,4):
        active=[d for d in rank[:K] if full[d]]
        f=[(d,)*4 for d in active]
        for name,at in [('last',last),('suffix',full),('static',static)]:
            ts={i:k for k,d in enumerate(active) for i in at[d]}
            ready[f'{name}{K}']=(ts,f)
    return ready

def periodic_support(trace,patterns):
    seq=collections.defaultdict(list)
    for i,(p,v,c,s,a,q,d) in enumerate(trace):seq[p].append((i,d))
    best=None
    result=None
    for word in patterns:
        P=len(word)
        marked={}
        repeated=0;count=0
        for a in seq.values():
            opts=[]
            for at,d in enumerate(word):
                k=0;j=at
                for t,y in reversed(a):
                    if t==0 or y!=word[j]:break
                    k+=1;j=(j-1)%P
                if k>P:opts.append((k,-at))
            if not opts:continue
            k,zz=max(opts)
            at=-zz
            for pos,(i,y) in enumerate(a[-k:]):
                phase=(at-k+1+pos)%P
                assert word[phase]==y and 0 not in marked
                marked[i]=phase
            repeated+=k-P
            count+=1
        rank=(repeated,len(marked),count,tuple(-z for z in word))
        if best is None or rank>best:
            best=rank
            result=(marked,[(d,)*4 for d in word],tuple((j+1)%P for j in range(P)),word)
    return result

def test_cycle():
    # Synthetic 5x5. The center repeatedly alternates exits right/left.
    n=5
    g=[]
    for y in range(n):
        for x in range(n):
            p=y*n+x
            g.append((p-n if y else p,p+n if y<n-1 else p,p-1 if x else p,p+1 if x<n-1 else p,p))
    start=2*n+1; right=2*n+3; top=n+3
    v=start
    a=[]
    for d in (3,3,2,2)*7+(3,3,0):
        u=g[v][d];a.append((v,u,0,0,0,0,d));v=u
    end=v
    assert v==top and v not in [p for p,*_ in a]
    case=(n,2,len(a),[start,end],g)
    z=periodic_support(a,((2,3),))
    assert len(z[0])>=14
    alt=temporal_compile(case,a,*z[:2],7,"direct",0,z[2])
    assert alt is not None and alt['tile_keys']>0
    return dict(length=len(a),tile_visits=len(z[0]),Q=alt['Q'],C=alt['C'],keys=alt['tile_keys'])
def compare_cycles():
    b=Path("ahc056_context_symbol_20261217/run")
    print(json.dumps({'synthetic':test_cycle()}),flush=True)
    for path in sorted((b/'corridor/in').glob('*.txt')):
        case=read_case(path)
        p=parse_output((b/'corridor-fixed'/f'{path.stem}.base.out').read_text(),case[0])
        trace=run(case,p)
        special=tails(trace)
        opt={'none':({},[],(),None),'constant2':(*special['suffix2'],tuple(range(len(special['suffix2'][1]))),None),
             'opposite2':periodic_support(trace,((0,1),(2,3))),
             'any2':periodic_support(trace,tuple(itertools.combinations(range(4),2)))}
        q0=p[1];qs=sorted({max(4,q0+i) for i in (-2,0,2)})
        report={}
        for lab,(tile,nodes,nxt,word) in opt.items():
            z=[]
            if not tile:nodes=[];nxt=()
            for q in qs:
                for mode in (0,1):
                    a=temporal_compile(case,trace,tile,nodes,q,"direct" if tile else "none",mode,nxt)
                    if a:z.append(dict(mode=mode,**a))
            report[lab]=dict(best=min(z,key=lambda a:(a["cost"],a["rules"],a["Q"])) if z else None,
                             legal=len(z),work=len(qs)*2,tile_visits=len(tile),types=len(nodes),word=word)
        print(json.dumps(dict(case=path.stem,N=case[0],steps=len(trace),old=p[0]+p[1],oldQ=p[1],arms=report),separators=(',',':')),flush=True)
if __name__=='__main__':compare_cycles()
