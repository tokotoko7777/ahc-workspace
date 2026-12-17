from tile_trace56 import *

def constrained_compile(case, trace, tiles, types, Q, policy, style):
    # Dynamic symbols and static tile symbols are disjoint. All inputs in
    # rules below are unique (dynamic by packing per q, static by table).
    n,K,T,goals,G=case
    m=len(trace); ct=len(types)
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
    if p0 in tiles:return None
    if not tiles:policy="none"
    canonical=(policy=="canonical")
    late=(policy=="late")
    if tiles and Q<4:return None
    assert policy in ("none","canonical","late")
    if late:assert types==[(0,1,2,3)]
    def allowed(s,i):
        if not i or trace[i-1][0] not in tiles:return True
        d=trace[i-1][-1]
        if canonical:return s==d
        if late:
            return (s>=4 or s==d) and road[s] in (-1,d)
        return True
    def add_bound(j,color):
        r=dyn[j]
        assert r[2]<0 and color>=ct
        r[2]=color
        exact[color,r[3],r[4]].append(j)
    def look(i,q,c):
        z=i-1
        # Find the preceding dynamic step through a whole macro run, so the
        # relevant incoming normal rule's output state can still be steered.
        while z>=0 and trace[z][0] in tiles:z-=1
        if z<0:return 0
        u=trace[z][0]
        want=c if u==trace[i][0] else needed[u]
        d=trace[z][-1]
        if want<0:return 2 if reverse[q,d] else 0
        if exact[want,q,d]:return 3
        return 1 if any(dyn[j][2]<0 for j in free[q,d]) else 0
    for i in range(m-1,-1,-1):
        p,r,c,s,a,q,d=trace[i]
        if p in tiles:
            assert i
            enter=trace[i-1][-1]
            tile=tiles[p]
            assert types[tile][enter]==d
            if canonical:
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
            z=(tile,qout,d)
            if (tile,qi) in stat:assert stat[tile,qi]==z
            else:stat[tile,qi]=z;reusable_blocks+=1
            needed[p]=tile
            nxt=qi
            continue
        if i and trace[i-1][0] in tiles:boundaries+=1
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
    return dict(C=C,Q=Q,cost=C+Q,rules=len(R),hits=hits,forced_boundaries=boundaries,
                tile_keys=reusable_blocks,road_states=sum(d>=0 for d in road))

def core_tiles(trace,tile):
    # Remove cells that never share a straight run edge with another eligible cell.
    links=set()
    for p,u,c,s,a,q,d in trace:
        if p in tile and u in tile:links|={p,u}
    return {p:c for p,c in tile.items() if p in links}

def compare():
    b=Path("ahc056_context_symbol_20261217/run")
    data=sorted((b/'corridor/in').glob('*.txt'))
    for path in data:
        case=read_case(path)
        p=parse_output((b/'corridor-fixed'/f'{path.stem}.base.out').read_text(),case[0])
        trace=run(case,p)
        opts=tile_choices(specs(trace,case[0]*case[0]),collections.Counter(r[0] for r in trace))
        bare=opts["none"]
        tile=opts["straight"]
        core=(core_tiles(trace,tile[0]),tile[1])
        if not core[0]:core=bare
        q0=p[1]
        qs=sorted(set(max(4,q0+i) for i in (-2,0,2)))
        policy={"none":(bare,"none"),"canonical":(tile,"canonical"),
                "late":(tile,"late"),"core":(core,"late")}
        reports={}
        for lab,(opt,style) in policy.items():
            z=[]
            for q in qs:
                for mode in (0,1):
                    a=constrained_compile(case,trace,*opt,q,style,mode)
                    if a:z.append(dict(mode=mode,**a))
            reports[lab]=dict(best=min(z,key=lambda a:(a["cost"],a["rules"],a["Q"])) if z else None,
                              legal=len(z),work=len(qs)*2)
        print(json.dumps(dict(case=path.stem,N=case[0],length=len(trace),old=p[0]+p[1],
             actual_q=q0,tile_cells=len(tile[0]),core_cells=len(core[0]),arms=reports),
            separators=(',',':')),flush=True)
if __name__=='__main__':compare()
